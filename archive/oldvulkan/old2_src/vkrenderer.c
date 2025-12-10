#include "dbc/render/vulkan/vkrenderer.h"

#include <dbc/render/vulkan/vkutilfuncs.h>

#define VK_VERBOSE(...) dbc_logWrite(self->vklog, DBC_LOGLEVEL_VERBOSE, __VA_ARGS__)
#define VK_TRACE(...) dbc_logWrite(self->vklog, DBC_LOGLEVEL_TRACE, __VA_ARGS__)
#define VK_INFO(...) dbc_logWrite(self->vklog, DBC_LOGLEVEL_INFO, __VA_ARGS__)
#define VK_WARN(...) dbc_logWrite(self->vklog, DBC_LOGLEVEL_WARN, __VA_ARGS__)
#define VK_ERROR(...) dbc_logWrite(self->vklog, DBC_LOGLEVEL_ERROR, __VA_ARGS__)
#define VK_FATAL(...) dbc_logWrite(self->vklog, DBC_LOGLEVEL_FATAL, __VA_ARGS__)

#define VK_DEFAULT_ATTACHMENTS DBC_WINATTACHMENT_COLOR


static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
    void* pUserData) {

    VkRenderer* self = pUserData;

    switch (messageSeverity) {
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT:
            dbc_logWrite(self->vklog, DBC_LOGLEVEL_VERBOSE, "{char*}", pCallbackData->pMessage); break;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:
            dbc_logWrite(self->vklog, DBC_LOGLEVEL_TRACE, "{char*}", pCallbackData->pMessage); break;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
            dbc_logWrite(self->vklog, DBC_LOGLEVEL_INFO, "{char*}", pCallbackData->pMessage); break;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_FLAG_BITS_MAX_ENUM_EXT:
            dbc_logWrite(self->vklog, DBC_LOGLEVEL_ERROR, "{char*}", pCallbackData->pMessage); break;
    }

    return VK_FALSE;
}




ErrorCode __dbc_vkMethodInit(DBCRendererVtable* s, DBCOptWindow* window, DBCRenderContext* nullable ctx);
ErrorCode __dbc_vkWindowExtensions(DBCOptWindow* window, const char** extOut, size_t* countOut);
ErrorCode __dbc_vkCreateInstance(VkRenderer* self, DBCOptWindow* window, DBCRenderContext* ctx);
ErrorCode __dbc_vkPickPhysicalDevice(VkRenderer* self, DBCOptWindow* window, DBCRenderContext* ctx);
ErrorCode __dbc_vkEnumerateDevices(VkRenderer* self, DBCOptWindow* window, DBCRenderContext* ctx, VkPhysicalDeviceInfo** infoOut, size_t* countOut);
ErrorCode __dbc_vkCreateLogicalDevice(VkRenderer* self, DBCOptWindow* window, DBCRenderContext* ctx);


/** The initialization method for the vulkan renderer. Handles the global vulkan init.
 * @param s The renderer instance
 * @param window The initial window to bind to
 * @param ctx The optional use context
 * @return ERR_BAD_ENVIRON
 * @return ERR_NO_MATCH
 * @return ERR_NOT_SUPPORTED
 * @return ERR_SUCCESS
 */
ErrorCode __dbc_vkMethodInit(DBCRendererVtable* s, DBCOptWindow* window, DBCRenderContext* nullable ctx) {
    if (volkInitialize() != VK_SUCCESS) {
        return ERR_BAD_ENVIRON;
    }

    DBCRenderContext realctx = {0};
    DBCRenderContext* c = &realctx;
    if (ctx) { realctx = *ctx; }

    if (!realctx.allocator) { realctx.allocator = dbc_globalAllocator(); }
    if (realctx.appName.len == 0) { realctx.appName = dbc_strviewFromCstr("DBC"); }
    if (realctx.attachments == DBC_WINATTACHENT_NONE) {
        realctx.attachments = VK_DEFAULT_ATTACHMENTS;
    }

    VkRenderer* self = (VkRenderer*)s;
    self->alloc = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();

    ErrorCode code;
    if ((code = dbc_logCreate("VULKAN", dbc_logGetLevel(DBC_CORE_LOG), &self->vklog))) {
        return code;
    }

    if ((code = dbc_vkExtensionManagerInit(self, &self->extensions))) {
        return code;
    }

    DBC_SCRATCH_PUSH();

    size_t windowExtCount;
    __dbc_vkWindowExtensions(window, NULL, &windowExtCount);

    const char** windowExtensions = dbc_alloc(dbc_scratchAllocator(), windowExtCount * sizeof(const char*));
    __dbc_vkWindowExtensions(window, windowExtensions, &windowExtCount);

    for(size_t i = 0; i < windowExtCount; i++) {
        DBC_ASSERT(windowExtensions[i], "Window extension null");
        if ((code = self->extensions.pushRequiredInstanceExtension(&self->extensions, windowExtensions[i]))) {
            return code;
        }
    }

    if ((code = self->extensions.validateInstanceExtensions(&self->extensions))) { goto fail; }
    if ((code = self->extensions.validateLayers(&self->extensions))) { goto fail; }

    if ((code = __dbc_vkCreateInstance(self, window, c))) { goto fail; }

    if ((code = dbc_vkWindowManagerInit(&self->windowManager, self))) { goto fail; }
    if ((code = self->windowManager.bindWindow(&self->windowManager, window, true, c->attachments))) { goto fail; }

    if ((code = __dbc_vkPickPhysicalDevice(self, window, c))) { goto fail; }
    if ((code = __dbc_vkCreateLogicalDevice(self, window, c))) { goto fail; }

    if ((code = dbc_vkAssetStorageInit(self, &self->assetStorage))) { goto fail; }

    if (ctx && ctx->vulkan.gpuAllocatorOverride) {
        self->gpuAllocator = ctx->vulkan.gpuAllocatorOverride;
        VK_VERBOSE("Using user-supplied vulkan allocator");
    }
    else {
        if (((code = dbc_vkVMAAllocatorInit(self, &self->gpuAllocator))) != ERR_SUCCESS) {
            VK_VERBOSE("Failed to init VMA allocator with code {code}, falling back to internal freelist", code);
            if ((code = dbc_vkFreelistAllocatorInit(self, &self->gpuAllocator))) {
                goto fail;
            }
        }
    }



    DBC_SCRATCH_POP();
    return ERR_SUCCESS;

fail:
    VK_ERROR("Failed to initialize renderer: {code}", code);
    DBC_SCRATCH_POP();
    self->vtable.deinit((DBCRendererVtable*)self);
    return code;
}

ErrorCode __dbc_vkCreateLogicalDevice(VkRenderer* self, DBCOptWindow* window, DBCRenderContext* ctx) {

    size_t queueCount =
        self->global.physicalDeviceInfo.graphicsFamily != self->global.physicalDeviceInfo.presentFamily ?
            2 : 1;

    VkDeviceQueueCreateInfo* queueCreateInfos = dbc_alloc(dbc_scratchAllocator(), queueCount * sizeof(VkDeviceQueueCreateInfo));
    if (!queueCreateInfos) { return ERR_ALLOC_FAIL; }

    float priority = 1.0f;
    for(size_t i = 0; i < queueCount; i++) {
        queueCreateInfos[i] = (VkDeviceQueueCreateInfo){
            .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
            .queueFamilyIndex = i == 0 ? self->global.physicalDeviceInfo.graphicsFamily : self->global.physicalDeviceInfo.presentFamily,
            .queueCount = 1,
            .pQueuePriorities = &priority
        };
    }

    ErrorCode code;

    uint32_t extensionCount;
    if ((code = self->extensions.enumerateDeviceExtensions(&self->extensions, &extensionCount, NULL))) { return code; }

    const char** extensions = dbc_alloc(dbc_scratchAllocator(), extensionCount * sizeof(char*));
    if ((code = self->extensions.enumerateDeviceExtensions(&self->extensions, &extensionCount, extensions))) { return code; }

    uint32_t layerCount;
    if ((code = self->extensions.enumerateLayers(&self->extensions, &layerCount, NULL))) { return code; }

    const char** layers = dbc_alloc(dbc_scratchAllocator(), layerCount * sizeof(char*));
    if ((code = self->extensions.enumerateLayers(&self->extensions, &layerCount, layers))) { return code; }


    VkPhysicalDeviceDynamicRenderingFeaturesKHR dynamicRenderingFeatures = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR,
        .dynamicRendering = VK_OPT_EXT_DYNAMIC_RENDER_SUPPORTED
    };

    VkPhysicalDeviceFeatures deviceFeatures = {
    };

    VkDeviceCreateInfo createInfo = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .pQueueCreateInfos = queueCreateInfos,
        .queueCreateInfoCount = queueCount,
        .pEnabledFeatures = &deviceFeatures,
        .enabledExtensionCount = extensionCount,
        .ppEnabledExtensionNames = extensions,
        .enabledLayerCount = layerCount,
        .ppEnabledLayerNames = layers,
        .pNext = &dynamicRenderingFeatures
    };

    if (vkCreateDevice(self->global.physicalDeviceInfo.dev, &createInfo, self->global.cpualloc, &self->global.device) != VK_SUCCESS) {
        return ERR_LIBRARY_CALL_FAIL;
    }

    vkGetDeviceQueue(self->global.device, self->global.physicalDeviceInfo.graphicsFamily, 0, &self->global.graphicsQueue);
    vkGetDeviceQueue(self->global.device, self->global.physicalDeviceInfo.presentFamily, 0, &self->global.presentFamily);

    volkLoadDevice(self->global.device);

    if ((code = self->extensions.loadOptionalDeviceExtensions(&self->extensions))) {
        return code;
    }

    return ERR_SUCCESS;
}



/** Enumerate all the physical devices on the machine
 *
 * @param self The renderer
 * @param window The initial window
 * @param ctx The renderer context
 * @param infoOut Where the array will be written to
 * @param countOut The size of the array written out
 * @return ERR_NOT_SUPPORTED - if no gpus are found
 * @return ERR_SUCCESS
 */
ErrorCode __dbc_vkEnumerateDevices(VkRenderer* self, DBCOptWindow* window, DBCRenderContext* ctx, VkPhysicalDeviceInfo** infoOut, size_t* countOut) {
    uint32_t devCount;
    vkEnumeratePhysicalDevices(self->global.instance, &devCount, NULL);

    if (devCount == 0) {
        return ERR_NOT_SUPPORTED;
    }

    VkPhysicalDeviceInfo* infos = dbc_alloc(dbc_scratchAllocator(), devCount * sizeof(VkPhysicalDeviceInfo));
    if (!infos) { return ERR_ALLOC_FAIL; }
    memset(infos, 0, devCount * sizeof(VkPhysicalDeviceInfo));

    VkPhysicalDevice* physdevs = dbc_alloc(dbc_scratchAllocator(), devCount * sizeof(VkPhysicalDevice));
    if (!physdevs) { return ERR_ALLOC_FAIL; }
    memset(physdevs, 0, devCount * sizeof(VkPhysicalDevice));

    vkEnumeratePhysicalDevices(self->global.instance, &devCount, physdevs);

    ErrorCode code;
    for(size_t i = 0; i < devCount; i++) {
        if ((code = dbc_vkPhysicalDeviceInfoInit(self, window, physdevs[i], &infos[i]))) {
            return code;
        }
   }

    *infoOut = infos;
    *countOut = devCount;

    return ERR_SUCCESS;
}

ErrorCode __dbc_vkPickPhysicalDevice(VkRenderer* self, DBCOptWindow* window, DBCRenderContext* ctx) {
    VkPhysicalDeviceInfo* infos;
    size_t infoCount;
    ErrorCode code;

    if ((code = __dbc_vkEnumerateDevices(self, window, ctx, &infos, &infoCount))) {
        return code;
    }


    ssize_t bestIndex = -1;
    uint32_t bestScore = 0;
    for(size_t i = 0; i < infoCount; i++) {
        if (infos[i].score > bestScore) {
            bestScore = infos[i].score;
            bestIndex = i;
        }
    }

    if (bestIndex == -1) {
        VK_ERROR("No suitable GPU");
        return ERR_NOT_SUPPORTED;
    }

    VK_INFO("Chosen GPU: {char*}", &infos[bestIndex].properties.deviceName);

    self->global.physicalDeviceInfo = infos[bestIndex];

    if ((code = self->extensions.validateOptionalDeviceExtensions(&self->extensions, &self->global.physicalDeviceInfo))) {
        return code;
    }

    return ERR_SUCCESS;
}

ErrorCode __dbc_vkCreateInstance(VkRenderer* self, DBCOptWindow* window, DBCRenderContext* ctx) {
    VkApplicationInfo appInfo = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = ctx->appName.data,
        .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
        .pEngineName = "DBC",
        .engineVersion = VK_MAKE_VERSION(1, 0, 0),
        .apiVersion = VK_API_VERSION_1_2
    };

    ErrorCode code;
    VkResult result;

    uint32_t extensionCount;
    if ((code = self->extensions.enumerateInstanceExtensions(&self->extensions, &extensionCount, NULL))) { return code; }

    const char** extensions = dbc_alloc(dbc_scratchAllocator(), extensionCount * sizeof(char*));
    if ((code = self->extensions.enumerateInstanceExtensions(&self->extensions, &extensionCount, extensions))) { return code; }

    uint32_t layerCount;
    if ((code = self->extensions.enumerateLayers(&self->extensions, &layerCount, NULL))) { return code; }

    const char** layers = dbc_alloc(dbc_scratchAllocator(), layerCount * sizeof(char*));
    if ((code = self->extensions.enumerateLayers(&self->extensions, &layerCount, layers))) { return code; }

    VkInstanceCreateInfo createInfo = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &appInfo,
        .enabledExtensionCount = extensionCount,
        .ppEnabledExtensionNames = extensions,
        .enabledLayerCount = layerCount,
        .ppEnabledLayerNames = layers
    };

    if ((result = vkCreateInstance(&createInfo, self->global.cpualloc, &self->global.instance)) != VK_SUCCESS) {
        return dbc_vkErrToDBCErr(result);
    }

    volkLoadInstance(self->global.instance);

    #if DBC_DEBUG
    VkDebugUtilsMessengerCreateInfoEXT debugInfo = {
        .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
        .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
        .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
        .pfnUserCallback = debugCallback,
        .pUserData = (void*)self
    };

    if ((result = vkCreateDebugUtilsMessengerEXT(self->global.instance, &debugInfo, self->global.cpualloc, &self->global.debugMessenger)) != VK_SUCCESS) {
        return dbc_vkErrToDBCErr(result);
    }
    #endif


    return ERR_SUCCESS;
}


ErrorCode __dbc_vkWindowExtensions(DBCOptWindow* window, const char** extOut, size_t* countOut) {
    const char* ext;

    switch(window->backend) {
        #if VK_USE_PLATFORM_XLIB_KHR
        case DBC_WIN_BACKEND_X11: ext = VK_KHR_XLIB_SURFACE_EXTENSION_NAME; break;
        #endif

        #if VK_USE_PLATFORM_XCB_KHR
        case DBC_WIN_BACKEND_XCB: ext = VK_KHR_XCB_SURFACE_EXTENSION_NAME; break;
        #endif

        #if VK_USE_PLATFORM_WAYLAND_KHR
        case DBC_WIN_BACKEND_WAYLAND: ext = VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME; break;
        #endif

        #if VK_USE_PLATFORM_WIN32_KHR
        case DBC_WIN_BACKEND_WINDOWS: ext = VK_KHR_WIN32_SURFACE_EXTENSION_NAME; break;
        #endif

        default:
            return ERR_BAD_ENVIRON;
    }

    if (countOut) { *countOut = 1; }
    if (extOut) { *extOut = ext; }
    return ERR_SUCCESS;
}

ErrorCode __dbc_vkMethodBind(DBCRendererVtable* s, DBCOptWindow* win, DBCRenderContext* nullable ctx) {
    VkRenderer* self = (VkRenderer*)s;

    DBCWindowAttachments attachments = ctx && ctx->attachments != DBC_WINATTACHENT_NONE ? ctx->attachments : VK_DEFAULT_ATTACHMENTS;

    return self->windowManager.bindWindow(&self->windowManager, win, false, attachments);
}

ErrorCode  __dbc_vkMethodUnbind(DBCRendererVtable* s, DBCOptWindow* win) {
    VkRenderer* self = (VkRenderer*)s;
    ErrorCode code = self->windowManager.unbindWindow(&self->windowManager, win);
    if (code) { VK_WARN("Failed to unbind window: {code}", code); }
    return code;
}



void __dbc_vkMethodDeinit(DBCRendererVtable* s) {
    VkRenderer* self = (VkRenderer*)s;

    if (self->assetStorage.deinit) { self->assetStorage.deinit(&self->assetStorage); }
    if (self->gpuAllocator && self->gpuAllocator->deinit) { self->gpuAllocator->deinit(self->gpuAllocator); }
    if (self->windowManager.deinit) { self->windowManager.deinit(&self->windowManager); }
    if (self->extensions.deinit) { self->extensions.deinit(&self->extensions); }


    if (self->global.device) {
        vkDeviceWaitIdle(self->global.device);
        vkDestroyDevice(self->global.device, self->global.cpualloc);
    }

    if (self->global.debugMessenger) {
        vkDestroyDebugUtilsMessengerEXT(self->global.instance, self->global.debugMessenger, self->global.cpualloc);
    }

    if (self->global.instance) {
        vkDestroyInstance(self->global.instance, self->global.cpualloc);
    }

    DBCAllocator* a = self->alloc;
    memset(self, 0, sizeof(*self));
    dbc_free(a, self);
}











extern ErrorCode __dbc_vkMethodDispatch(DBCRendererVtable* s, DBCOptWindow* window, DBCRenderCommand* command);




DBCOptRenderer dbc_vulkanCreate(DBCAllocator* allocator) {
    VkRenderer* vk = dbc_alloc(allocator, sizeof(VkRenderer));
    if (!vk) {
        return (DBCOptRenderer){ .code = ERR_ALLOC_FAIL };
    }

    memset(vk, 0, sizeof(*vk));

    vk->vtable = (DBCRendererVtable){
        .init = __dbc_vkMethodInit,
        .bind =  __dbc_vkMethodBind,
        .unbind = __dbc_vkMethodUnbind,
        .deinit = __dbc_vkMethodDeinit,
        .submit = __dbc_vkMethodDispatch
    };

    return (DBCOptRenderer){
        .valid = true,
        .renderer = (DBCRendererVtable*)vk
    };
}