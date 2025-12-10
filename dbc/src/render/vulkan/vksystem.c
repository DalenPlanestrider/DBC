#include "dbc/system/file.h"
#include "dbc/render/vulkan/vksystem.h"
#include "dbc/render/vulkan/vkallocator.h"
#include "dbc/render/vulkan/vkextension.h"
#include "dbc/render/vulkan/vklog.h"
#include "dbc/render/vulkan/vkphysdevinfo.h"
#include "dbc/render/vulkan/vkrendertarget.h"
#include "dbc/render/vulkan/vkrendersource.h"
#include "dbc/render/vulkan/vkresourceman.h"
#include "dbc/render/vulkan/vkstate.h"

#if VK_USE_PLATFORM_XCB_KHR
#include "dbc/platform/linux/window/xcb.h"
#endif

#if VK_USE_PLATFORM_WAYLAND_KHR
#include "dbc/platform/linux/window/wayland.h"
#endif

#define VULKAN_LOG_LEVEL dbc_logGetLevel(DBC_CORE_LOG)

static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
    void* pUserData) {

    DBCVkSystem* self = pUserData;

    switch (messageSeverity) {
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT:
            VK_VERBOSE(self, "{char*}", pCallbackData->pMessage); break;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:
            VK_TRACE(self, "{char*}", pCallbackData->pMessage); break;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
            VK_INFO(self, "{char*}", pCallbackData->pMessage); break;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_FLAG_BITS_MAX_ENUM_EXT:
            VK_ERROR(self, "{char*}", pCallbackData->pMessage); break;
    }

    return VK_FALSE;
}

static DBCLog globalVulkanLog;
static bool globalVulkanLogMade = false;

ErrorCode dbc_vkSystemInitBase(DBCVkSystem* self, DBCRenderBuilder* builder) {
    DBC_ASSERT(self->initState == DBCVK_INIT_UNINIT, "Invalid init state for base init");

    DBCAllocator* scr = dbc_scratchAllocator();
    if (!scr || !dbc_allocatorHasTrait(scr, DBC_ALLOCATOR_CHECKPOINT)) {
        DBC_ERROR("The vulkan system relies quite heavily on a checkpointable scratch allocator being available");
        return ERR_ALLOC_UNSUITABLE;
    }

    VkResult result;
    ErrorCode code;

    if (!globalVulkanLogMade) {
        if ((code = dbc_logCreate("VULKAN", VULKAN_LOG_LEVEL, &globalVulkanLog))) {
            DBC_ERROR("Failed to create vulkan log");
            return code;
        }

        dbc_formatTagRegister("vkresult", dbc_vkErrPrint);

        #if DBC_LIBRARY_SPIRV_REFLECT_PRESENT
        dbc_formatTagRegister("spvresult", dbc_spvErrPrint);
        #endif

        globalVulkanLogMade = true;
    }

    self->vklog = globalVulkanLog;

    if ((result = volkInitialize()) != VK_SUCCESS) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(self, "Failed to initialize volk: {code}", code);
        return code;
    }

    self->initState = DBCVK_INIT_EXTENSIONS;
    return ERR_SUCCESS;
}

ErrorCode dbc_vkSystemInitExtensions(DBCVkSystem* self, DBCRenderBuilder* builder) {
    DBC_ASSERT(self->initState == DBCVK_INIT_EXTENSIONS, "Invalid init state for extension init");

    ErrorCode code = ERR_SUCCESS;

    try(dbc_vkExtCreate(self, &self->extensions)) {
        goto error;
    }

    try(dbc_vkExtAddRequiredInstanceExtension(self->extensions, VK_KHR_SURFACE_EXTENSION_NAME)) {
        goto error;
    }

    #if DBC_DEBUG
    try(dbc_vkExtAddRequiredInstanceExtension(self->extensions, VK_EXT_DEBUG_UTILS_EXTENSION_NAME)) { goto error;}
    #endif

    for (size_t i = 0; i < arraylen(builder->renderTargets); i++) {
        if (builder->renderTargets[i].type == DBC_RENDERTARGET_TYPE_NONE) { break; }

        if (builder->renderTargets[i].type == DBC_RENDERTARGET_TYPE_WINDOW) {
            uint32_t api = builder->renderTargets[i].as.window->parent->api;

            switch (api) {
                #if VK_USE_PLATFORM_XLIB_KHR
                case DBC_WINDOWAPI_X11:
                    try (dbc_vkExtAddRequiredInstanceExtension(self->extensions, VK_KHR_XLIB_SURFACE_EXTENSION_NAME)) { goto error; }
                    break;
                #endif

                #if VK_USE_PLATFORM_XCB_KHR
                case DBC_WINDOWAPI_XCB:
                    try (dbc_vkExtAddRequiredInstanceExtension(self->extensions, VK_KHR_XCB_SURFACE_EXTENSION_NAME)) { goto error; }
                    break;
                #endif

                #if VK_USE_PLATFORM_WAYLAND_KHR
                case DBC_WINDOWAPI_WAYLAND:
                    try (dbc_vkExtAddRequiredInstanceExtension(self->extensions, VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME)) { goto error; }
                    break;
                #endif

                #if VK_USE_PLATFORM_WIN32_KHR
                case DBC_WINDOWAPI_WIN32
                    try (dbc_vkExtAddRequiredInstanceExtension(self->extensions, VK_KHR_WIN32_SURFACE_EXTENSION_NAME)) { goto error; }
                    break;
                #endif

                default:
                    code = ERR_NO_MATCH;
                    VK_ERROR(self, "Unsupported window API: {uint32}", api);
                    goto error;
            }
        }
    }

    try(dbc_vkExtAddRequiredDeviceExtension(self->extensions, VK_KHR_SWAPCHAIN_EXTENSION_NAME)) { goto error; }
    try(dbc_vkExtAddRequiredDeviceExtension(self->extensions, VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME)) { goto error; }

    try(dbc_vkExtAddOptionalDeviceExtension(self->extensions, VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME)) { goto error; }

    self->initState = DBCVK_INIT_INSTANCE;
error:
    if (code) {
        dbc_vkExtDestroy(self->extensions);
    }

    return code;
}

ErrorCode dbc_vkSystemInitInstance(DBCVkSystem* self, DBCRenderBuilder* builder) {
    DBC_ASSERT(self->initState == DBCVK_INIT_INSTANCE, "Invalid init state for instance init");

    DBC_SCRATCH_PUSH();
    ErrorCode code = ERR_SUCCESS;
    VkResult result = VK_SUCCESS;

    size_t extCount = 0, layerCount = 0;
    const char** extList = NULL;
    const char** layerList = NULL;

    try(dbc_vkExtValidateAndCreateInstanceExtensionList(self->extensions, &extCount, NULL)) { goto error; }

    if (extCount > 0) {
        extList = dbc_alloc(dbc_scratchAllocator(), extCount * sizeof(*extList));
        if (!extList) { code = ERR_ALLOC_FAIL; goto error; }

        try(dbc_vkExtValidateAndCreateInstanceExtensionList(self->extensions, &extCount, extList)) { goto error; }
    }


    try(dbc_vkExtValidateAndCreateLayerList(self->extensions, &layerCount, NULL)) { goto error; }


    if (layerCount > 0) {
        layerList = dbc_alloc(dbc_scratchAllocator(), layerCount * sizeof(*layerList));
        if (!layerList) { code = ERR_ALLOC_FAIL; goto error; }

        try(dbc_vkExtValidateAndCreateLayerList(self->extensions, &layerCount, layerList)) { goto error; }
    }

    VkApplicationInfo appInfo = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .apiVersion = VK_API_VERSION_1_3,
        .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
        .engineVersion = VK_MAKE_VERSION(1, 0, 0),
        .pEngineName = "DBC",
        .pApplicationName = builder->appName[0] == '\0' ? builder->appName : "DBC"
    };

    VkInstanceCreateInfo instanceInfo = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .enabledExtensionCount = extCount,
        .ppEnabledExtensionNames = (const char* const *)extList,
        .enabledLayerCount = layerCount,
        .ppEnabledLayerNames = (const char* const*)layerList,
        .pApplicationInfo = &appInfo
    };

    if ((result = vkCreateInstance(&instanceInfo, self->cpuAllocator, &self->instance))) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(self, "Failed to create instance: {code}", code);
        goto error;
    }

    VK_VERBOSE(self, "Instance creation successful. Extensions:");
    for(size_t i = 0; i < extCount; i++) {
        VK_VERBOSE(self, "\t{char*}", extList[i]);
    }

    volkLoadInstance(self->instance);

    #if DBC_DEBUG
    VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
        .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
        .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
        .pfnUserCallback = debugCallback,
        .pUserData = self
    };

    if ((result = vkCreateDebugUtilsMessengerEXT(self->instance, &debugCreateInfo, self->cpuAllocator, &self->debugMessenger))) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(self, "Failed to create debug messenger: {code}", code);
        goto error;
    }
    #endif

    self->initState = DBCVK_INIT_SURFACES;
error:
    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_vkSystemInitSurfaces(DBCVkSystem* self, DBCRenderBuilder* builder) {
    DBC_ASSERT(self->initState == DBCVK_INIT_SURFACES, "Invalid init state for surface init");

    ErrorCode code = ERR_SUCCESS;
    VkResult result = VK_SUCCESS;

    size_t targetCount = 0;
    for (size_t i = 0; i < arraylen(builder->renderTargets); i++) {
        if (builder->renderTargets[i].type == DBC_RENDERTARGET_TYPE_NONE) { break; }
        targetCount++;
    }

    self->renderTargets = dbc_alloc(self->base.allocator, targetCount * sizeof(DBCVkRenderTarget));
    if (!self->renderTargets) { code = ERR_ALLOC_FAIL; goto error; }

    self->renderTargetCount = targetCount;

    for (size_t i = 0; i < targetCount; i++) {
        DBCVkRenderTarget* target = &self->renderTargets[i];
        memset(target, 0, sizeof(*target));

        switch (builder->renderTargets[i].type) {
            case DBC_RENDERTARGET_TYPE_WINDOW: {
                target->type = DBC_RENDERTARGET_TYPE_WINDOW;
                target->as.windowData.window = builder->renderTargets[i].as.window;
            } break;
            case DBC_RENDERTARGET_TYPE_MEMBUF: {
                code = ERR_NOT_IMPLEMENTED;
            } break;
            default:
                code = ERR_NO_MATCH;
                VK_ERROR(self, "Unsupported render target type: {uint32}", builder->renderTargets[i].type);
                goto error;
        }
    }

    for (size_t i = 0; i < targetCount; i++) {
        DBCVkRenderTarget* target = &self->renderTargets[i];
        if (target->type != DBC_RENDERTARGET_TYPE_WINDOW) { continue; }

        switch (target->as.windowData.window->parent->api) {
            #if VK_USE_PLATFORM_XLIB_KHR
            case DBC_WINDOWAPI_X11: {
                code = ERR_NOT_IMPLEMENTED;
                goto error;
            } break;
            #endif

            #if VK_USE_PLATFORM_XCB_KHR
            case DBC_WINDOWAPI_XCB: {
                DBCXCBSystem* system = (DBCXCBSystem*)target->as.windowData.window->parent;
                DBCXCBWindow* xcbwin = (DBCXCBWindow*)target->as.windowData.window;

                VkXcbSurfaceCreateInfoKHR createInfo = {
                    .sType = VK_STRUCTURE_TYPE_XCB_SURFACE_CREATE_INFO_KHR,
                    .window = xcbwin->window,
                    .connection = system->conn
                };

                if ((result = vkCreateXcbSurfaceKHR(self->instance, &createInfo, self->cpuAllocator, &target->as.windowData.surface))) {
                    code = dbc_vkErrToDBCErr(result);
                    VK_ERROR(self, "Failed to create XCB surface: {code}", code);
                    goto error;
                }
            } break;
            #endif

            #if VK_USE_PLATFORM_WAYLAND_KHR
            case DBC_WINDOWAPI_WAYLAND: {
                DBCWaylandWindowSystem* system = (DBCWaylandWindowSystem*)target->as.windowData.window->parent;
                DBCWaylandWindow* waylandwin = (DBCWaylandWindow*)target->as.windowData.window;

                VkWaylandSurfaceCreateInfoKHR createInfo = {
                    .sType = VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR,
                    .display = system->dpy,
                    .surface = waylandwin->surf
                };

                if ((result = vkCreateWaylandSurfaceKHR(self->instance, &createInfo, self->cpuAllocator, &target->as.windowData.surface))) {
                    code = dbc_vkErrToDBCErr(result);
                    VK_ERROR(self, "Failed to create Wayland surface: {code}", code);
                    goto error;
                }
            } break;
            #endif

            #if VK_USE_PLATFORM_WIN32_KHR
            case DBC_WINDOWAPI_WIN32: {
                code = ERR_NOT_IMPLEMENTED;
                goto error;
            } break;
            #endif

            default:
                code = ERR_NO_MATCH;
                VK_ERROR(self, "Unsupported window API: {uint32}", target->as.windowData.window->parent->api);
                goto error;
        }
    }

    self->initState = DBCVK_INIT_PHYSDEV;
error:
    return code;
}

ErrorCode dbc_vkSystemInitPhysDev(DBCVkSystem* self, DBCRenderBuilder* builder) {
    DBC_ASSERT(self->initState == DBCVK_INIT_PHYSDEV, "Invalid init state for physdev init");

    DBC_SCRATCH_PUSH();
    ErrorCode code = ERR_SUCCESS;

    DBCVkPhysicalDeviceInfo* infos;
    size_t devCount;

    try(dbc_vkEnumeratePhysicalDevices(self, builder, &devCount, NULL)) { goto error; }

    infos = dbc_alloc(dbc_scratchAllocator(), devCount * sizeof(*infos));
    if (!infos) { code = ERR_ALLOC_FAIL; goto error; }

    try(dbc_vkEnumeratePhysicalDevices(self, builder, &devCount, infos)) { goto error; }

    ssize_t maxIndex = -1;
    int64_t maxScore = -1;
    for (ssize_t i = 0; i < devCount; i++) {
        if (infos[i].score > 0) {
            if (infos[i].score > maxScore) {
                maxIndex = i;
                maxScore = infos[i].score;
            }
        }
    }

    if (maxIndex == -1) {
        code = ERR_INVALID_STATE;
        VK_ERROR(self, "No suitable physical device found");
        goto error;
    }

    self->physicalDeviceInfo = infos[maxIndex];

    VK_INFO(self, "Chosen Device:");
    VK_INFO(self, "\tName: {char*}", self->physicalDeviceInfo.properties.deviceName);
    VK_INFO(self, "\tVRAM: {bytes}", self->physicalDeviceInfo.memoryProperties.memoryHeaps[self->physicalDeviceInfo.localHeapIndex].size);
    VK_INFO(self, "\tMax Allocs: {uint32_t}", self->physicalDeviceInfo.properties.limits.maxMemoryAllocationCount);
    VK_INFO(self, "\tGranularity: {bytes}", self->physicalDeviceInfo.properties.limits.bufferImageGranularity);
    VK_INFO(self, "\tMax Tex Dim: {uint32_t}", self->physicalDeviceInfo.properties.limits.maxImageDimension2D);
    VK_INFO(self, "\tMax Push Size: {uint32_t}", self->physicalDeviceInfo.properties.limits.maxPushConstantsSize);

    self->initState = DBCVK_INIT_DEVICE;
error:
    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_vkSystemInitDevice(DBCVkSystem* self, DBCRenderBuilder* builder) {
    DBC_ASSERT(self->initState == DBCVK_INIT_DEVICE, "Invalid init state for device init");

    DBC_SCRATCH_PUSH();
    ErrorCode code = ERR_SUCCESS;
    VkResult result = VK_SUCCESS;

    const char** deviceExtensions = NULL;
    size_t deviceExtCount;

    const char** deviceLayers = NULL;
    size_t deviceLayerCount;

    try(dbc_vkExtValidateAndCreateDeviceExtensionList(self->extensions, &self->physicalDeviceInfo, &deviceExtCount, NULL)) {
        goto error;
    }

    if (deviceExtCount > 0) {
        deviceExtensions = dbc_alloc(dbc_scratchAllocator(), deviceExtCount * sizeof(*deviceExtensions));
        if (!deviceExtensions) { code = ERR_ALLOC_FAIL; goto error; }

        try(dbc_vkExtValidateAndCreateDeviceExtensionList(self->extensions, &self->physicalDeviceInfo, &deviceExtCount, deviceExtensions)) {
            goto error;
        }
    }

    try(dbc_vkExtValidateAndCreateLayerList(self->extensions, &deviceLayerCount, NULL)) {
        goto error;
    }

    if (deviceLayerCount > 0) {
        deviceLayers = dbc_alloc(dbc_scratchAllocator(), deviceLayerCount * sizeof(*deviceLayers));
        if (!deviceLayers) { code = ERR_ALLOC_FAIL; goto error; }

        try(dbc_vkExtValidateAndCreateLayerList(self->extensions, &deviceLayerCount, deviceLayers)) {
            goto error;
        }
    }


    size_t queueCount = self->physicalDeviceInfo.graphicsFamily != self->physicalDeviceInfo.presentFamily ? 2 : 1;

    VkDeviceQueueCreateInfo* queueCreateInfos = dbc_alloc(dbc_scratchAllocator(), queueCount * sizeof(VkDeviceQueueCreateInfo));
    if (!queueCreateInfos) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(self, "Failed to allocate scratch array for device queue creation infos");
        goto error;
    }

    memset(queueCreateInfos, 0, queueCount * sizeof(*queueCreateInfos));

    float priority = 1.0f;
    for(size_t i = 0; i < queueCount; i++) {
        queueCreateInfos[i] = (VkDeviceQueueCreateInfo){
            .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
            .queueFamilyIndex = i == 0 ? self->physicalDeviceInfo.graphicsFamily : self->physicalDeviceInfo.presentFamily,
            .queueCount = 1,
            .pQueuePriorities = &priority
        };
    }

    VkPhysicalDeviceDynamicRenderingFeaturesKHR dynamicRenderingFeatures = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR,
        .dynamicRendering = dbc_vkExtIsDeviceExtensionSupported(self->extensions, VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME)
    };

    VkPhysicalDeviceFeatures deviceFeatures = {
        .samplerAnisotropy = self->physicalDeviceInfo.features.samplerAnisotropy
    };

    VkDeviceCreateInfo deviceInfo = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .enabledExtensionCount = deviceExtCount,
        .ppEnabledExtensionNames = (const char* const*)deviceExtensions,
        .enabledLayerCount = deviceLayerCount,
        .ppEnabledLayerNames = (const char* const*)deviceLayers,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = queueCreateInfos,
        .pEnabledFeatures = &deviceFeatures,
        .pNext = &dynamicRenderingFeatures
    };

    result = vkCreateDevice(self->physicalDeviceInfo.physicalDevice, &deviceInfo, self->cpuAllocator, &self->device);
    if (result) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(self, "Failed to create device: {code}", code);
        goto error;
    }

    vkGetDeviceQueue(self->device, self->physicalDeviceInfo.graphicsFamily, 0, &self->graphicsQueue);
    vkGetDeviceQueue(self->device, self->physicalDeviceInfo.presentFamily, 0, &self->presentQueue);

    self->initState = DBCVK_INIT_ALLOCATOR;
error:
    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_vkSystemInitAllocator(DBCVkSystem* self, DBCRenderBuilder* builder) {
    DBC_ASSERT(self->initState == DBCVK_INIT_ALLOCATOR, "Invalid init state for allocator init");

    ErrorCode code = ERR_SUCCESS;
    VkResult result = VK_SUCCESS;

    if (builder->allocator) {
        DBCVkAllocator* allocator = (DBCVkAllocator*)builder->allocator;

        allocator->parent = self;
        try(allocator->vtable.init(allocator)) {
            goto error;
        }

        self->gpuAllocator = allocator;
    }
    else {
        DBCOptPointer (*const funcs[])(DBCVkSystem*) = {
            dbc_vkAllocatorVMA,
            dbc_vkAllocatorPassthrough,
            dbc_vkAllocatorFreelist,
            dbc_vkAllocatorArena
        };

        for (size_t i = 0; i < arraylen(funcs); i++) {
            DBCOptPointer opt = funcs[i](self);
            if (!opt.valid) {
                VK_VERBOSE(self, "Allocator number {size_t} failed to create with code {code}, trying next...", i, opt.code);
                continue;
            }

            DBCVkAllocator* allocator = opt.pointer;
            allocator->parent = self;

            try(allocator->vtable.init(allocator)) {
                VK_VERBOSE(self, "Allocator number {size_t} failed init with code {code}, trying next...", i, code);
                continue;
            }

            self->gpuAllocator = allocator;
            break;
        }
    }

    if (!self->gpuAllocator) {
        code = ERR_NO_ALLOCATOR;
        VK_ERROR(self, "No GPU allocator could be created");
        goto error;
    }

    self->initState = DBCVK_INIT_RENDERTARGETS;
error:
    return code;
}

ErrorCode dbc_vkSystemInitRenderTargets(DBCVkSystem* self, DBCRenderBuilder* builder) {
    DBC_ASSERT(self->initState == DBCVK_INIT_RENDERTARGETS, "Invalid init state for render target init");

    DBC_SCRATCH_PUSH();
    ErrorCode code = ERR_SUCCESS;


    for (size_t i = 0; i < self->renderTargetCount; i++) {
        DBCVkRenderTarget* target = &self->renderTargets[i];

        if (target->type == DBC_RENDERTARGET_TYPE_WINDOW) {
            target->as.windowData.window->renderData = self;
            target->as.windowData.window->vtable.renderResize = dbc_vkWindowResizeCallback;

            target->as.windowData.surfaceFormat = self->physicalDeviceInfo.surfaceFormats[0];
            for (size_t j = 0; j < arraylen(self->physicalDeviceInfo.surfaceFormats); j++) {
                const VkSurfaceFormatKHR* format = &self->physicalDeviceInfo.surfaceFormats[j];

                if (format->format == VK_FORMAT_B8G8R8A8_SRGB && format->colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
                    target->as.windowData.surfaceFormat = *format;
                    break;
                }
            }

            target->as.windowData.presentMode = VK_PRESENT_MODE_FIFO_KHR;
            for (size_t j = 0; j < arraylen(self->physicalDeviceInfo.presentModes); j++) {
                const VkPresentModeKHR* mode = &self->physicalDeviceInfo.presentModes[j];

                if (*mode == VK_PRESENT_MODE_MAILBOX_KHR) {
                    target->as.windowData.presentMode = *mode;
                    break;
                }
            }

            if (self->physicalDeviceInfo.surfaceCapabilities.currentExtent.width != UINT32_MAX) {
                target->as.windowData.swapExtent = self->physicalDeviceInfo.surfaceCapabilities.currentExtent;
            }
            else {
                const DBCWindow* window = target->as.windowData.window;
                const VkSurfaceCapabilitiesKHR* caps = &self->physicalDeviceInfo.surfaceCapabilities;

                target->as.windowData.swapExtent = (VkExtent2D){
                    .width = CLAMP(window->width, caps->minImageExtent.width, caps->maxImageExtent.width),
                    .height = CLAMP(window->height, caps->minImageExtent.height, caps->maxImageExtent.height)
                };
            }

        }
        else {
            code = ERR_NOT_IMPLEMENTED;
            VK_ERROR(self, "Unsupported render target type: {uint32}", builder->renderTargets[i].type);
            goto end;
        }

    }

    self->initState = DBCVK_INIT_RENDERSOURCES;

end:
    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_vkSystemInitRenderSources(DBCVkSystem* self, DBCRenderBuilder* builder) {
    DBC_ASSERT(self->initState == DBCVK_INIT_RENDERSOURCES, "Invalid init state for render source init");

    ErrorCode code = ERR_SUCCESS;

    for (size_t i = 0; i < arraylen(builder->renderSources); i++) {
        if (!builder->renderSources[i].active) { break; }
        self->renderSourceCount++;
    }

    self->renderSources = dbc_alloc(self->base.allocator, self->renderSourceCount * sizeof(*self->renderSources));
    if (!self->renderSources) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(self, "Failed to allocate render source array");
        goto end;
    }

    for (size_t i = 0; i < self->renderSourceCount; i++) {
        DBCVkRenderSource* source = &self->renderSources[i];

        try(dbc_vkSourceInit(self, builder, i, source)) {
            goto end;
        }
    }

    self->initState = DBCVK_INIT_FINALIZE;

end:
    return code;
}

ErrorCode dbc_vkSystemInitFinal(DBCVkSystem* self, DBCRenderBuilder* builder) {
    DBC_ASSERT(self->initState == DBCVK_INIT_FINALIZE, "Invalid init state for final init");

    ErrorCode code = ERR_SUCCESS;

    try(dbc_vkResourceManagerCreate(self, &self->resources)) {
        return code;
    }

    try(dbc_vkStateCreate(self, &self->state)) {
        return code;
    }

    try(dbc_vkResourceLoadDefaults(self->resources)) {
        return code;
    }

    self->initState = DBCVK_INIT_DONE;
    return code;
}


ErrorCode dbc_vkSystemInitPump(DBCRenderSystem* s, DBCRenderBuilder* builder) {
    DBCVkSystem* self = (DBCVkSystem*)s;

    ErrorCode code = ERR_SUCCESS;
    while (self->initState < DBCVK_INIT_DONE && !code) {
        switch (self->initState) {
            case DBCVK_INIT_UNINIT: code = dbc_vkSystemInitBase(self, builder); break;
            case DBCVK_INIT_EXTENSIONS: code = dbc_vkSystemInitExtensions(self, builder); break;
            case DBCVK_INIT_INSTANCE: code = dbc_vkSystemInitInstance(self, builder); break;
            case DBCVK_INIT_SURFACES: code = dbc_vkSystemInitSurfaces(self, builder); break;
            case DBCVK_INIT_PHYSDEV: code = dbc_vkSystemInitPhysDev(self, builder); break;
            case DBCVK_INIT_DEVICE: code = dbc_vkSystemInitDevice(self, builder); break;
            case DBCVK_INIT_ALLOCATOR: code = dbc_vkSystemInitAllocator(self, builder); break;
            case DBCVK_INIT_RENDERTARGETS: code = dbc_vkSystemInitRenderTargets(self, builder); break;
            case DBCVK_INIT_RENDERSOURCES: code = dbc_vkSystemInitRenderSources(self, builder); break;
            case DBCVK_INIT_FINALIZE: code = dbc_vkSystemInitFinal(self, builder); break;
            default:
                code = ERR_NO_MATCH;
                VK_ERROR(self, "Invalid init state: {uint32}", self->initState);
                break;
        }
    }

    return code;
}

void dbc_vkSystemDeinit(DBCRenderSystem* s) {
    DBCVkSystem* self = (DBCVkSystem*)s;

    dbc_vkResourceManagerDestroy(self->resources);
    dbc_vkStateDestroy(self->state);

    for (size_t i = 0; i < self->renderSourceCount; i++) {
        dbc_vkSourceDeinit(&self->renderSources[i]);
    }

    for (size_t i = 0; i < self->renderTargetCount; i++) {
        DBCVkRenderTarget* target = &self->renderTargets[i];

        if (target->type == DBC_RENDERTARGET_TYPE_WINDOW) {
            DBCWindow* window = target->as.windowData.window;
            window->renderData = NULL;
            window->vtable.renderResize = NULL;
        }
    }

    dbc_free(self->base.allocator, self->renderSources);
    dbc_free(self->base.allocator, self->renderTargets);

    self->renderSources = NULL;
    self->renderTargets = NULL;
    self->renderSourceCount = 0;
    self->renderTargetCount = 0;

    if (self->gpuAllocator) {
        self->gpuAllocator->vtable.deinit(self->gpuAllocator);
        self->gpuAllocator = NULL;
    }

    if (self->device) {
        vkDestroyDevice(self->device, self->cpuAllocator);
        self->device = NULL;
    }

    #if DBC_DEBUG
    if (self->debugMessenger) {
        vkDestroyDebugUtilsMessengerEXT(self->instance, self->debugMessenger, self->cpuAllocator);
        self->debugMessenger = VK_NULL_HANDLE;
    }
    #endif

    if (self->instance) {
        vkDestroyInstance(self->instance, self->cpuAllocator);
        self->instance = NULL;
    }

    dbc_vkExtDestroy(self->extensions);

    volkFinalize();

    memset(self, 0, sizeof(*self));

}

ErrorCode dbc_vkSystemSubmit(DBCRenderSystem* s, DBCRenderSource* src, DBCRenderCommand* cmd);

DBCOptPointer dbc_vkSystemAllocate(DBCAllocator* alloc) {
    if (!dbc_allocatorHasTrait(alloc, DBC_ALLOCATOR_INDIVIDUAL_FREE)) {
        DBC_ERROR("Systems largely have to be allocated by allocators capable of individual freeing");
        return (DBCOptPointer){ .code = ERR_ALLOC_UNSUITABLE };
    }

    DBCVkSystem* system = dbc_alloc(alloc, sizeof(DBCVkSystem));
    if (!system) {
        return (DBCOptPointer){
            .code = ERR_ALLOC_FAIL,
            .pointer = system
        };
    }

    memset(system, 0, sizeof(*system));

    system->base.allocator = alloc;
    system->base.api = DBC_RENDERAPI_VULKAN;
    system->base.vtable = (DBCRenderSystemVtable){
        .init = dbc_vkSystemInitPump,
        .deinit = dbc_vkSystemDeinit,
        .submit = dbc_vkSystemSubmit
    };

    return (DBCOptPointer){
        .valid = true,
        .pointer = system
    };
}

ErrorCode dbc_vkSystemSupported() {
#if DBC_OS_LINUX
    const char* anyof[] = { "libvulkan.so.1", "libvulkan.so" };
#elif DBC_OS_WINDOWS
    const char* anyof[] = { "vulkan-1.dll" };
#endif

    strbuf buf = dbc_strbufStack(4096);

    for(size_t i = 0; i < sizeof(anyof) / sizeof(anyof[0]); i++) {
        if (dbc_libraryLocate(anyof[i], &buf) == ERR_SUCCESS) {
            return ERR_SUCCESS;
        }
    }

    return ERR_BAD_ENVIRON;
}