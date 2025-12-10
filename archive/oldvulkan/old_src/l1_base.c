#include "dbc/render/vulkan/l0_util.h"
#include "dbc/render/vulkan/l1_base.h"
#include "dbc/render/vulkan/l2_window.h"
#include "dbc/render/vulkan/l3_alloc.h"
#include "dbc/render/vulkan/l4_asset.h"
#include "dbc/render/vulkan/l5_dispatch.h"

#include "dbc/allocator.h"
#include "dbc/log.h"
#include "dbc/container.h"

CPPGUARD

static const char* vkBaseInstanceExtensions[] = {
    VK_KHR_SURFACE_EXTENSION_NAME,

    #if DBC_DEBUG
    VK_EXT_DEBUG_UTILS_EXTENSION_NAME,
    #endif
};



static const char* vkBaseDeviceExtensions[] = {
    VK_KHR_SWAPCHAIN_EXTENSION_NAME,
};

static const char* vkValidationLayers[] = {
    #if DBC_DEBUG
    "VK_LAYER_KHRONOS_validation"
    #endif
};


DBCLog vklog;

static VKAPI_ATTR VkBool32 VKAPI_CALL __dbc_vkDebugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity, VkDebugUtilsMessageTypeFlagsEXT messageType, const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData, void* pUserData) {
    if (dbc_strnequalCToC(pCallbackData->pMessage, "Device Extension", 16)) {
        return VK_FALSE;
    }

    switch (messageSeverity) {
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT:
            VK_VERBOSE("{char*}", pCallbackData->pMessage); break;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:
            VK_INFO("{char*}", pCallbackData->pMessage); break;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
            VK_WARN("{char*}", pCallbackData->pMessage); break;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_FLAG_BITS_MAX_ENUM_EXT:
            VK_ERROR("{char*}", pCallbackData->pMessage); break;
    }

    return VK_FALSE;
}


typedef struct DBCPhysDevInfo {
    VkPhysicalDevice physDev;
    VkPhysicalDeviceProperties physDevProps;
    VkPhysDevQueues physDevQueues;
    uint32_t extCount;
    VkExtensionProperties* extensions;
    bool extensionsMet;
    VkSwapSupportDetails* swapSupport;
    bool suitable;
    size_t score;
} DBCPhysDevInfo;

typedef struct DBCOptPhysDevInfoArr {
    bool valid;
    ErrorCode code;
    DBCPhysDevInfo* infos;
    size_t count;
} DBCOptPhysDevInfoArr;


static DBCOptPhysDevInfoArr __dbc_vkPhysDevInfos(DBCVulkanRenderer* vk, VkWindowScope* vkwin) {

    // Enumerate devies
    uint32_t physDevCount = 0;
    vkEnumeratePhysicalDevices(vk->instance, &physDevCount, NULL);

    DBCPhysDevInfo* infos = dbc_alloc(vk->tAlloc, physDevCount * sizeof(DBCPhysDevInfo));
    if (!infos) { return (DBCOptPhysDevInfoArr){ .code = ERR_ALLOC_FAIL }; }

    memset(infos, 0, physDevCount * sizeof(*infos));

    VkPhysicalDevice* physDevs = dbc_alloc(vk->tAlloc, physDevCount * sizeof(VkPhysicalDevice));
    if (!physDevs) { return (DBCOptPhysDevInfoArr){ .code = ERR_ALLOC_FAIL }; }

    vkEnumeratePhysicalDevices(vk->instance, &physDevCount, physDevs);

    for(size_t i = 0; i < physDevCount; i++) {
        // Get device and properties
        DBCPhysDevInfo* info = &infos[i];
        info->physDev = physDevs[i];
        vkGetPhysicalDeviceProperties(info->physDev, &info->physDevProps);

        // Score the device
        if (info->physDevProps.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
            info->score += 1000;
        }

        info->score += info->physDevProps.limits.maxImageDimension2D;

        // Ensure it has graphics and present queues
        uint32_t queueFamCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(info->physDev, &queueFamCount, NULL);

        VkQueueFamilyProperties* queueFamProps = dbc_alloc(vk->tAlloc, queueFamCount * sizeof(VkQueueFamilyProperties));
        if (!queueFamProps) {
            VK_WARN("Failed to allocate VkQueueFamilyProperties*");
            continue;
        }

        vkGetPhysicalDeviceQueueFamilyProperties(info->physDev, &queueFamCount, queueFamProps);


        for(size_t j = 0; j < queueFamCount; j++) {
            if (queueFamProps[j].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
                info->physDevQueues.graphicsFamily = j;
                info->physDevQueues.graphicsPresent = true;
            }

            
            VkBool32 presentSupport = false;
            vkGetPhysicalDeviceSurfaceSupportKHR(info->physDev, j, vkwin->surface, &presentSupport);

            if (presentSupport) {
                info->physDevQueues.presentFamily = j;
                info->physDevQueues.presentPresent = true;
            }
        }

        if (!info->physDevQueues.graphicsPresent || !info->physDevQueues.presentPresent) {
            continue;
        }

        // Verify it supports all our required device extensions
        uint32_t physDevExtCount = 0;
        vkEnumerateDeviceExtensionProperties(info->physDev, NULL, &physDevExtCount, NULL);

        VkExtensionProperties* physDevExtProps = dbc_alloc(vk->tAlloc, physDevExtCount * sizeof(VkExtensionProperties));
        if (!physDevExtProps) {
            VK_WARN("Failed to allocate device VkExtensionProperties*");
            continue;
        }


        vkEnumerateDeviceExtensionProperties(info->physDev, NULL, &physDevExtCount, physDevExtProps);

        info->extensions = physDevExtProps;
        info->extCount = physDevExtCount;

        for(size_t j = 0; j < sizeof(vkBaseDeviceExtensions) / sizeof(vkBaseDeviceExtensions[0]); j++) {
            bool found = false;

            for(size_t k = 0; k < physDevExtCount; k++) {
                if (dbc_strequalCToC(vkBaseDeviceExtensions[j], physDevExtProps[k].extensionName)) {
                    found = true;
                    break;
                }
            }

            if (!found) {
                break;
            }
            else if (j == (sizeof(vkBaseDeviceExtensions) / sizeof(vkBaseDeviceExtensions[0])) - 1) {
                info->extensionsMet = true;
            }
        }

        info->swapSupport = dbc_vkSwapSupportQuery(vk, vk->tAlloc, vkwin, info->physDev);

        // Verify our physical device can render to the surface, and get the swapchain details we'll need later
        if (
            info->extensionsMet && 
            info->physDevQueues.graphicsPresent && 
            info->physDevQueues.presentPresent &&
            info->swapSupport->formatCount > 0 &&
            info->swapSupport->presentModeCount > 0
        ) {
            info->suitable = true;
        }
    }


    return (DBCOptPhysDevInfoArr){
        .valid = true,
        .code = ERR_SUCCESS,
        .infos = infos,
        .count = physDevCount
    };
}




static ErrorCode __dbc_vulkanMethodInit(DBCRendererVtable* rend, DBCOptWindow* window, DBCRenderContext* nullable ctx) {
    DBCVulkanRenderer* vk = (DBCVulkanRenderer*)rend;

    // prelimary lib loading and checks
    if (volkInitialize() != VK_SUCCESS) {
        return ERR_BAD_ENVIRON;
    }

    ErrorCode code;

    if ((code = dbc_logCreate("VULKAN", dbc_logGetLevel(DBC_CORE_LOG), &vklog)) != ERR_SUCCESS) {
        return code;
    }

    if ((code = dbc_formatTagRegister("vkresult", dbc_vkUtilResultPrinter)) != ERR_SUCCESS) {
        return code;
    }

    if ((code = dbc_formatTagRegister("vkshader", dbc_vkUtilPrintShader)) != ERR_SUCCESS) {
        return code;
    }

    DBCAllocator* pAlloc = ctx && ctx->vulkan.permAlloc ? ctx->vulkan.permAlloc: dbc_globalAllocator();
    DBCAllocator* tAlloc = ctx && ctx->vulkan.tempAlloc ? ctx->vulkan.tempAlloc : NULL;

    if (!pAlloc) {
        VK_ERROR("No persistent allocator available");
        return ERR_NO_ALLOCATOR;
    }

    if (!tAlloc) {
        if ((code = dbc_arenaAllocator(&vk->defaultTemp))) {
            VK_ERROR("Failed to init arena allocator: {code}", code);
            return code;
        }


        tAlloc = (DBCAllocator*)&vk->defaultTemp;
    }

    if (!dbc_allocatorHasTrait(tAlloc, DBC_ALLOCATOR_ARENA_FREE)) {
        VK_ERROR("Temp allocator must be resettable");
        return ERR_ALLOC_UNSUITABLE;
    }

    if (!dbc_allocatorHasTrait(pAlloc, DBC_ALLOCATOR_INDIVIDUAL_FREE)) {
        VK_ERROR("Persistent allocator must be individually freeable");
        return ERR_ALLOC_UNSUITABLE;
    }

    vk->pAlloc = pAlloc;
    vk->tAlloc = tAlloc;
   

    // Collect extensions and validation layers, verify they are available
    const char* winExt = NULL;
    const char* winFunc = NULL;

    const char** extensions = NULL;
    const char** layers = NULL;

    ssize_t winExtensionCount = dbc_vkWindowExtensions(window, NULL);
    if (winExtensionCount == -1) {
        VK_ERROR("Don't know what extension to load for this window");
        code = ERR_BAD_ENVIRON;
        goto fail;
    }

    size_t extCount = sizeof(vkBaseInstanceExtensions) / sizeof(vkBaseInstanceExtensions[0]) + winExtensionCount;
    size_t layerCount = sizeof(vkValidationLayers) / sizeof(vkValidationLayers[0]);
    size_t activeLayers = 0;

    ErrorCode found = ERR_NO_MATCH;
    uint32_t extensionsAvail = 0;
    uint32_t layersAvail = 0;


    extensions = dbc_alloc(vk->tAlloc, extCount * sizeof(char*));
    if (!extensions) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR("Failed to allocate extensions char**");
        goto fail;
    }

    layers = dbc_alloc(vk->tAlloc, layerCount * sizeof(char*));

    for(size_t i = 0; i < sizeof(vkBaseInstanceExtensions) / sizeof(vkBaseInstanceExtensions[0]); i++) {
        extensions[i] = vkBaseInstanceExtensions[i];
    }

    dbc_vkWindowExtensions(window, extensions + (sizeof(vkBaseInstanceExtensions) / sizeof(vkBaseInstanceExtensions[0])));

    vkEnumerateInstanceExtensionProperties(NULL, &extensionsAvail, NULL);

    VkExtensionProperties* extProps = dbc_alloc(vk->tAlloc, extensionsAvail * sizeof(VkExtensionProperties));
    if (!extProps) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR("Failed to allocate VkExtensionProperties*");
        goto fail;
    }

    vkEnumerateInstanceExtensionProperties(NULL, &extensionsAvail, extProps);

    vkEnumerateInstanceLayerProperties(&layersAvail, NULL);

    VkLayerProperties* layerProps = dbc_alloc(vk->tAlloc, layersAvail * sizeof(VkLayerProperties));
    if (!layerProps) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR("Failed to allocate VkLayerProperties");
        goto fail;
    }

    vkEnumerateInstanceLayerProperties(&layersAvail, layerProps);


    for(size_t i = 0; i < extCount; i++) {
        found = ERR_NO_MATCH;

        for(size_t j = 0; j < extensionsAvail; j++) {
            if (dbc_strequalCToC(extensions[i], extProps[j].extensionName)) {
                found = ERR_SUCCESS;
                break;
            }
        }

        if (found != ERR_SUCCESS) {
            VK_ERROR("Extension not available: {char*}", extensions[i]);
            code = found;
            goto fail;
        }
    }

    for(size_t i = 0; i < sizeof(vkValidationLayers) / sizeof(vkValidationLayers[0]); i++) {
        found = ERR_NO_MATCH;

        for (size_t j = 0; j < layersAvail; j++) {
            if (dbc_strequalCToC(vkValidationLayers[i], layerProps[j].layerName)) {
                found = ERR_SUCCESS;
                break;
            } 
        }

        if (found != ERR_SUCCESS) {
            VK_WARN("Layer not available: {char*}", vkValidationLayers[i]);
        }
        else {
            layers[activeLayers] = vkValidationLayers[i];
            activeLayers++;
        }
    }

    // Actually create instance
    VkApplicationInfo appInfo = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = ctx && ctx->appName.len > 0 ? ctx->appName.data : "DBC",
        .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
        .pEngineName = "DBC",
        .engineVersion = VK_MAKE_VERSION(1, 0, 0),
        .apiVersion = VK_API_VERSION_1_2
    };

    VkInstanceCreateInfo createInfo = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &appInfo,
        .enabledExtensionCount = extCount,
        .ppEnabledExtensionNames = extensions,
        .ppEnabledLayerNames = layers,
        .enabledLayerCount = activeLayers
    };

    VkResult result;
    if ((result = vkCreateInstance(&createInfo, vk->vkCPUAlloc, &vk->instance)) != VK_SUCCESS) {
        VK_ERROR("Failed to create instance: {vkresult}", result);
        code = ERR_SYSCALL_FAIL;
        goto fail;
    }

    volkLoadInstance(vk->instance);

    VkDebugUtilsMessengerCreateInfoEXT dbgCreate = {
        .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
        .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
        .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
        .pfnUserCallback = __dbc_vkDebugCallback,
    };

    #if DBC_DEBUG
    if ((result = vkCreateDebugUtilsMessengerEXT(vk->instance, &dbgCreate, vk->vkCPUAlloc, &vk->debugMessenger))) {
        VK_ERROR("Failed to create debug messenger: {vkresult}", result);
    }
    #endif

    // Choose a physical device
    if ((code = dbc_vkWindowSurfaceInit(vk ,window))) {
        VK_ERROR("Failed to init the initial surface: {code}", code);
        goto fail;
    }

    DBCOptPhysDevInfoArr physDevInfos = __dbc_vkPhysDevInfos(vk, (VkWindowScope*)window->scope);

    if (!physDevInfos.valid) {
        VK_ERROR("Failed to get physDevInfos: {code}", physDevInfos.code);
        code = physDevInfos.code;
        goto fail;
    }

    DBCPhysDevInfo* chosenPhysDev = NULL;

    for(size_t i = 0; i < physDevInfos.count; i++) {
        if (
            (chosenPhysDev == NULL && physDevInfos.infos[i].suitable) || 
            (chosenPhysDev != NULL && physDevInfos.infos[i].suitable && physDevInfos.infos[i].score > chosenPhysDev->score)
        ) {
            chosenPhysDev = &physDevInfos.infos[i];
        }
    }

    if (!chosenPhysDev) {
        VK_ERROR("No physical device available");
        code = ERR_BAD_ENVIRON;
        goto fail;
    }

    vk->physDev = chosenPhysDev->physDev;
    vk->physDevQueues = chosenPhysDev->physDevQueues;

    ((VkWindowScope*)window->scope)->swapSupportDetails = dbc_vkSwapSupportDetailsClone(chosenPhysDev->swapSupport, window->allocator);

    VK_INFO("Chosen GPU: {char*}", chosenPhysDev->physDevProps.deviceName);

    // Create the logical device/queues
    float queuePriority = 1.0f;

    VkDeviceQueueCreateInfo queueCreateInfos[2];

    queueCreateInfos[0] = (VkDeviceQueueCreateInfo){
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = vk->physDevQueues.graphicsFamily,
        .queueCount = 1,
        .pQueuePriorities = &queuePriority,
    };

    queueCreateInfos[1] = (VkDeviceQueueCreateInfo){
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = vk->physDevQueues.presentFamily,
        .queueCount = 1,
        .pQueuePriorities = &queuePriority,
    };

    VkPhysicalDeviceFeatures usedPhysDevFeatures = {0};

    VkDeviceCreateInfo devCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .pQueueCreateInfos = queueCreateInfos,
        .queueCreateInfoCount = sizeof(queueCreateInfos) / sizeof(queueCreateInfos[0]),
        .pEnabledFeatures = &usedPhysDevFeatures,
        .ppEnabledExtensionNames = vkBaseDeviceExtensions,
        .enabledExtensionCount = sizeof(vkBaseDeviceExtensions) / sizeof(vkBaseDeviceExtensions[0])
    };

    if ((result = vkCreateDevice(vk->physDev, &devCreateInfo, vk->vkCPUAlloc, &vk->device)) != VK_SUCCESS) {
        VK_ERROR("Failed to create logical device: {vkresult}", result);
        code = ERR_SYSCALL_FAIL;
        goto fail;
    }

    vkGetDeviceQueue(vk->device, vk->physDevQueues.graphicsFamily, 0, &vk->graphicsQueue);
    vkGetDeviceQueue(vk->device, vk->physDevQueues.presentFamily, 0, &vk->presentQueue);


    if ((code = dbc_vkWindowSwapchainInit(vk, window)) != ERR_SUCCESS) {
        VK_ERROR("Failed to init initial swapchain: {code}", code);
        goto fail;
    }


    // Create the render pass that all windows/shaders share
    VkAttachmentDescription colorAttachment = {
        .format = ((VkWindowScope*)window->scope)->swapFormat.format,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
        .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        .finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
    };

    VkAttachmentReference colorAttachmentRef = {
        .attachment = 0,
        .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
    };

    VkSubpassDescription subpass = {
        .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
        .colorAttachmentCount = 1,
        .pColorAttachments = &colorAttachmentRef
    };

    VkSubpassDependency dependency = {
        .srcSubpass = VK_SUBPASS_EXTERNAL,
        .dstSubpass = 0,
        .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        .srcAccessMask = 0,
        .dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT
    };

    

    VkRenderPassCreateInfo renderPassInfo = {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
        .attachmentCount = 1,
        .pAttachments = &colorAttachment,
        .subpassCount = 1,
        .pSubpasses = &subpass,
        .dependencyCount = 1,
        .pDependencies = &dependency
    };

    if ((result = vkCreateRenderPass(vk->device, &renderPassInfo, vk->vkCPUAlloc, &vk->renderPass)) != VK_SUCCESS) {
        VK_ERROR("Failed to create render pass: {vkresult}", result);
        code = ERR_SYSCALL_FAIL;
        goto fail;
    }


    // init the asset storage and gpu allocator
    VkOptAssets optAsset = dbc_vkAssetsInit(vk->pAlloc);
    if (!optAsset.valid) {
        VK_ERROR("Failed to create the asset storage");
        code = optAsset.code;
        goto fail;
    }

    vk->assets = optAsset.assets;


    if (ctx && ctx->vulkan.gpuAllocatorOverride) {
        vk->gpuAllocator = (VkAllocator*)ctx->vulkan.gpuAllocatorOverride;

        if (!dbc_vkValidateAllocatorVtable(&vk->gpuAllocator->vtable)) {
            VK_ERROR("A user supplied vulkan GPU allocator has an invalid vtable");
            code = ERR_INVALID_STATE;
            goto fail; 
        }
    }
    else {
        vk->gpuAllocator = dbc_vkAllocatorInit(vk->pAlloc, VK_ALLOCATOR_DONT_CARE);
        
        if (!vk->gpuAllocator) {
            VK_ERROR("Failed to allocate the default vulkan GPU allocator");
            return ERR_ALLOC_FAIL;
        }
    }

    if ((code = vk->gpuAllocator->vtable.init(vk->gpuAllocator, vk)) != ERR_SUCCESS) {
        VK_ERROR("Failed to init vulkan GPU allocator: {code}", code);
        goto fail;
    } 


    dbc_allocatorReset(vk->tAlloc);
    return ERR_SUCCESS;

fail:
    dbc_allocatorReset(vk->tAlloc);
    return code;
}

static void __dbc_vulkanMethodDeinit(DBCRendererVtable* rend) {
    DBCVulkanRenderer* vk = (DBCVulkanRenderer*)rend;

    if (vk->assets) {
        dbc_vkAssetsDeinit(vk, vk->assets);
    }

    if (vk->gpuAllocator) {
        vk->gpuAllocator->vtable.deinit(vk->gpuAllocator);
    }

    if (vk->renderPass != VK_NULL_HANDLE) {
        vkDestroyRenderPass(vk->device, vk->renderPass, vk->vkCPUAlloc);
    }

    if (vk->device != VK_NULL_HANDLE) {
        vkDestroyDevice(vk->device, vk->vkCPUAlloc);
    }

    #if DBC_DEBUG
    if (vk->debugMessenger != VK_NULL_HANDLE) {
        vkDestroyDebugUtilsMessengerEXT(vk->instance, vk->debugMessenger, vk->vkCPUAlloc);
    }
    #endif

    if (vk->instance != VK_NULL_HANDLE) {
        vkDestroyInstance(vk->instance, vk->vkCPUAlloc);
    }

    memset(&vk, 0, sizeof(vk));
}

static ErrorCode __dbc_vulkanWindowMethodResize(DBCOptWindow* window) {
    VkWindowScope* scope = window->scope;
    DBCVulkanRenderer* vk = scope->renderer;

    return dbc_vkWindowSwapchainResize(vk, window);
}



static ErrorCode __dbc_vulkanMethodBind(DBCRendererVtable* rend, DBCOptWindow* window) {
    PARAM_CHECK(window,
        return ERR_ILLEGAL_PARAMS;
    )

    DBCVulkanRenderer* vk = (DBCVulkanRenderer*)rend;

    ErrorCode code = dbc_vkWindowSurfaceInit(vk, window);
    if (code != ERR_SUCCESS && code != ERR_ALREADY_INIT) {
        return code;
    }
    
    code = dbc_vkWindowSwapchainInit(vk, window);
    if (code != ERR_SUCCESS && code != ERR_ALREADY_INIT) {
        return code;
    }

    code = dbc_vkWindowFramebufferInit(vk, window);
    if (code != ERR_SUCCESS && code != ERR_ALREADY_INIT) {
        return code;
    }

    code = dbc_vkWindowCommandBufferInit(vk, window);
    if (code != ERR_SUCCESS && code != ERR_ALREADY_INIT) {
        return code;
    }

    code = dbc_vkWindowSyncPrimitivesInit(vk, window);
    if (code != ERR_SUCCESS && code != ERR_ALREADY_INIT) {
        return code;
    }

    code = dbc_vkWindowFrameStateInit(vk, window);
    if (code != ERR_SUCCESS && code != ERR_ALREADY_INIT) {
        return code;
    }

    window->vtable.renderResize = __dbc_vulkanWindowMethodResize;

    return ERR_SUCCESS;
}

static ErrorCode __dbc_vulkanMethodUnbind(DBCRendererVtable* rend, DBCOptWindow* window) {
    DBCVulkanRenderer* vk = (DBCVulkanRenderer*)rend;

    window->vtable.renderResize = NULL;

    dbc_vkwWindowFrameStateDeinit(vk, window); 
    dbc_vkWindowCommandBufferDeinit(vk, window);
    dbc_vkWindowFramebufferDeinit(vk, window);
    dbc_vkWindowSwapchainDeinit(vk, window);
    dbc_vkWindowSurfaceDeinit(vk, window);

    return ERR_SUCCESS;
}

DBCRendererVtable* dbc_vulkanInit(DBCAllocator* allocator) {
    DBCAllocator* a = allocator ? allocator : dbc_globalAllocator();
    if (!a) { return NULL; }

    DBCVulkanRenderer* inst = dbc_alloc(a, sizeof(DBCVulkanRenderer));
    if (!inst) { return NULL; }

    memset(inst, 0, sizeof(*inst));

    inst->selfAllocator = a;

    inst->base = (DBCRenderer){
        .vtable = {
            .init = __dbc_vulkanMethodInit,
            .deinit = __dbc_vulkanMethodDeinit,
            .bind = __dbc_vulkanMethodBind,
            .unbind = __dbc_vulkanMethodUnbind,
            .submit = dbc_vulkankDispatchCommand
        }
    };

    return (DBCRendererVtable*)inst;
}

CPPEND
