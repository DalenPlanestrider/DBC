#include "dbc/render/vulkan/vksystem.h"
#include "dbc/system/file.h"
#include "dbc/render/vulkan/vkcommand.h"
#include "dbc/render/vulkan/vkallocator.h"
#include "dbc/render/vulkan/vksource.h"
#include "dbc/render/vulkan/vkasset.h"

#include "dbc/render/vulkan/vkgenshaders.h"


#if VK_USE_PLATFORM_WAYLAND_KHR
#include "dbc/platform/linux/window/wayland.h"
#endif

#if VK_USE_PLATFORM_XCB_KHR
#include "dbc/platform/linux/window/xcb.h"
#endif


static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
    void* pUserData) {

    DBCVkSystem* self = pUserData;

    switch (messageSeverity) {
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT:
            VK_VERBOSE(self->vklog, "{char*}", pCallbackData->pMessage); break;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:
            VK_TRACE(self->vklog, "{char*}", pCallbackData->pMessage); break;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
            VK_INFO(self->vklog, "{char*}", pCallbackData->pMessage); break;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_FLAG_BITS_MAX_ENUM_EXT:
            VK_ERROR(self->vklog, "{char*}", pCallbackData->pMessage); break;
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
        if ((code = dbc_logCreate("VULKAN", dbc_logGetLevel(DBC_CORE_LOG), &globalVulkanLog))) {
            DBC_ERROR("Failed to create vulkan log");
            return code;
        }

        dbc_formatTagRegister("vkresult", dbc_vkErrPrint);
        dbc_formatTagRegister("spvresult", dbc_spvErrPrint);
        globalVulkanLogMade = true;
    }

    self->vklog = globalVulkanLog;

    if ((result = volkInitialize()) != VK_SUCCESS) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(self->vklog, "Failed to initialize volk: {code}", code);
        return code;
    }

    self->assets.shaders = dbc_stableArrayInit(DBCVkShader, self->base.allocator);
    self->assets.textures = dbc_stableArrayInit(DBCVkTexture, self->base.allocator);
    self->assets.meshes = dbc_stableArrayInit(DBCVkMesh, self->base.allocator);
    self->assets.materials = dbc_stableArrayInit(DBCVkMaterial, self->base.allocator);
    self->assets.fonts = dbc_stableArrayInit(DBCVkFont, self->base.allocator);
    self->assets.textBuffers = dbc_stableArrayInit(DBCVkText, self->base.allocator);

    self->nextHandle = DBC_INVALID_RESOURCE + 1;
    self->descriptorPools = dbc_arrayInit(DBCVkDescriptorPool, self->base.allocator);

    self->initState = DBCVK_INIT_EXTENSIONS;
    return ERR_SUCCESS;
}

ErrorCode dbc_vkSystemInitExtensions(DBCVkSystem* self, DBCRenderBuilder* builder) {
    DBC_ASSERT(self->initState == DBCVK_INIT_EXTENSIONS, "Invalid init state for extension init");

    ErrorCode code = ERR_SUCCESS;
    VkResult result;

    DBC_SCRATCH_PUSH();

    // List of required extensions
    size_t reqExtCap = 256, reqExtCount = 0;
    strview* reqExtensionBuffer = dbc_alloc(dbc_scratchAllocator(), sizeof(strview) * reqExtCap);
    if (!reqExtensionBuffer) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(self->vklog, "Failed to allocate scratch buffer for extension strings");
        goto end;
    }

    reqExtensionBuffer[reqExtCount++] = dbc_strviewFromC(VK_KHR_SURFACE_EXTENSION_NAME);

    #if DBC_DEBUG
    reqExtensionBuffer[reqExtCount++] = dbc_strviewFromC(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    #endif

    // Build a set of all the window apis we use
    size_t windowTargetCount = 0;
    for(size_t i = 0; i < DBC_RENDERER_MAX_TARGETS; i++) {
        if (builder->renderTargets[i].type == DBC_RENDERTARGET_TYPE_NONE) { break; }
        if (builder->renderTargets[i].type == DBC_RENDERTARGET_TYPE_WINDOW) { windowTargetCount++; }
    }

    DBCWindowAPI* apis = dbc_alloc(dbc_scratchAllocator(), sizeof(DBCWindowAPI) * windowTargetCount);
    if (!apis) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(self->vklog, "Failed to allocate scratch buffer for window extension set");
        goto end;
    }

    size_t apiCount = 0;
    for(size_t i = 0; i < DBC_RENDERER_MAX_TARGETS; i++) {
        if (builder->renderTargets[i].type == DBC_RENDERTARGET_TYPE_NONE) { break; }
        if (builder->renderTargets[i].type == DBC_RENDERTARGET_TYPE_WINDOW) {
            for(size_t j = 0; j < apiCount; j++) {
                if (apis[j] == builder->renderTargets[i].as.window->parent->api) {
                    break;
                }
            }

            apis[apiCount++] = builder->renderTargets[i].as.window->parent->api;
        }
    }

    // Push the required window extensions
    for(size_t i = 0; i < apiCount; i++) {
        switch(apis[i]) {
            #if VK_USE_PLATFORM_XLIB_KHR
            case DBC_WINDOWAPI_X11: reqExtensionBuffer[reqExtCount++] = dbc_strviewFromC(VK_KHR_XLIB_SURFACE_EXTENSION_NAME); break;
            #endif

            #if VK_USE_PLATFORM_XCB_KHR
            case DBC_WINDOWAPI_XCB: reqExtensionBuffer[reqExtCount++] = dbc_strviewFromC(VK_KHR_XCB_SURFACE_EXTENSION_NAME); break;
            #endif

            #if VK_USE_PLATFORM_WAYLAND_KHR
            case DBC_WINDOWAPI_WAYLAND: reqExtensionBuffer[reqExtCount++] = dbc_strviewFromC(VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME); break;
            #endif

            #if VK_USE_PLATFORM_WIN32_KHR
            case DBC_WINDOWAPI_WINDOWS: reqExtensionBuffer[reqExtCount++] = dbc_strviewFrom(VK_KHR_WIN32_SURFACE_EXTENSION_NAME); break;
            #endif

            default:
                code = ERR_NO_MATCH;
                VK_ERROR(self->vklog, "Unrecognized window api for extension inclusion");
                goto end;
        }
    }

    // Validate we have the extensions we need
    VkExtensionProperties* extensions;
    uint32_t extensionCount;

    if ((result = vkEnumerateInstanceExtensionProperties(NULL, &extensionCount, NULL))) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(self->vklog, "Failed to enumerate instance extensions");
        goto end;
    }

    extensions = dbc_alloc(dbc_scratchAllocator(), extensionCount * sizeof(*extensions));
    if (!extensions) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(self->vklog, "Failed to allocate scratch array for instance extensions");
        goto end;
    }

    if ((result = vkEnumerateInstanceExtensionProperties(NULL, &extensionCount, extensions))) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(self->vklog, "Failed to enumerate instance extensions 2: electric boogaloo");
        goto end;
    }

    for(size_t i = 0; i < reqExtCount; i++) {
        bool found = false;

        for(size_t j = 0; j < extensionCount; j++) {
            if (dbc_strequalStrviewPtrToC(&reqExtensionBuffer[i], extensions[j].extensionName)) {
                found = true;
                break;
            }
        }

        if (!found) {
            VK_ERROR(self->vklog, "Required extension not present: {strview*}", &reqExtensionBuffer[i]);
            code = ERR_BAD_ENVIRON;
            goto end;
        }
    }

    self->extensions.requiredInstance = dbc_alloc(self->base.allocator, reqExtCount * sizeof(*self->extensions.requiredInstance));
    if (!self->extensions.requiredInstance) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(self->vklog, "Failed to allocate array for required instance extensions");
        goto end;
    }

    self->extensions.requiredInstanceCount = reqExtCount;

    for(size_t i = 0; i < reqExtCount; i++) {
        self->extensions.requiredInstance[i] = reqExtensionBuffer[i];
    }

    #if DBC_DEBUG
    self->extensions.layers = dbc_alloc(self->base.allocator, 1 * sizeof(*self->extensions.layers));
    if (!self->extensions.layers) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(self->vklog, "Failed to allocate array for required layers");
        goto end;
    }

    self->extensions.layerCount = 1;

    self->extensions.layers[0] = dbc_strviewFromC("VK_LAYER_KHRONOS_validation");
    #endif

    if (self->extensions.layerCount > 0) {
        VkLayerProperties* layerProperties;
        uint32_t layerCount;

        if ((result = vkEnumerateInstanceLayerProperties(&layerCount, NULL))) {
            code = dbc_vkErrToDBCErr(result);
            VK_ERROR(self->vklog, "Failed to enumerate instance layers");
            goto end;
        }

        if ((layerProperties = dbc_alloc(dbc_scratchAllocator(), layerCount * sizeof(*layerProperties))) == NULL) {
            code = ERR_ALLOC_FAIL;
            VK_ERROR(self->vklog, "Failed to allocate scratch array for instance layer properties");
            goto end;
        }

        if ((result = vkEnumerateInstanceLayerProperties(&layerCount, layerProperties))) {
            code = dbc_vkErrToDBCErr(result);
            VK_ERROR(self->vklog, "Failed to enumerate instance layers 2: electric boogaloo");
            goto end;
        }

        for(ssize_t i = 0; i < self->extensions.layerCount; i++) {
            bool found = false;

            for(size_t j = 0; j < layerCount; j++) {
                if (dbc_strequalStrviewPtrToC(&self->extensions.layers[i], layerProperties[j].layerName)) {
                    found = true;
                    break;
                }
            }

            if (!found) {
                VK_WARN(self->vklog, "Layer {strview*} not found, will not be enabled", &self->extensions.layers[i]);

                if (self->extensions.layerCount == 1) {
                    dbc_free(self->base.allocator, self->extensions.layers);
                    self->extensions.layerCount = 0;
                }
                else {
                    self->extensions.layers[i] = self->extensions.layers[self->extensions.layerCount - 1];
                    self->extensions.layerCount--;
                    i--;
                }
            }
        }
    }

    self->extensions.requiredDeviceCount = 2;
    if (!((self->extensions.requiredDevice = dbc_alloc(self->base.allocator, self->extensions.requiredDeviceCount * sizeof(*self->extensions.requiredDevice))))) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(self->vklog, "Failed to allocate array for required device extensions");
        goto end;
    }

    self->extensions.requiredDevice[0] = dbc_strviewFromC(VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME);
    self->extensions.requiredDevice[1] = dbc_strviewFromC(VK_KHR_SWAPCHAIN_EXTENSION_NAME);

end:
    if (code != ERR_SUCCESS) {
        if (self->extensions.layers) {
            dbc_free(self->base.allocator, self->extensions.layers);
            self->extensions.layerCount = 0;
        }
        if (self->extensions.requiredInstance) {
            dbc_free(self->base.allocator, self->extensions.requiredInstance);
            self->extensions.requiredInstanceCount = 0;
        }
        if (self->extensions.requiredDevice) {
            dbc_free(self->base.allocator, self->extensions.requiredDevice);
            self->extensions.requiredDeviceCount = 0;
        }
    }
    else {
        self->initState = DBCVK_INIT_INSTANCE;
    }

    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_vkSystemInitInstance(DBCVkSystem* self, DBCRenderBuilder* builder) {
    DBC_ASSERT(self->initState == DBCVK_INIT_INSTANCE, "Invalid state for creating instance");

    ErrorCode code = ERR_SUCCESS;
    VkResult result;

    DBC_SCRATCH_PUSH();
    uint32_t totalExt = self->extensions.requiredInstanceCount + self->extensions.optionalInstanceCount;

    const char** extensions = dbc_alloc(dbc_scratchAllocator(), totalExt * sizeof(char*));
    if (!extensions) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(self->vklog, "Failed to allocate const char** scratch array for storing extensions/passing to instance creation");
        goto end;
    }

    for(size_t i = 0; i < totalExt; i++) {
        if (i < self->extensions.requiredInstanceCount) {
            extensions[i] = self->extensions.requiredInstance[i].data;
        }
        else {
            extensions[i] = self->extensions.optionalInstance[i - self->extensions.requiredInstanceCount].data;
        }
    }

    const char** layers = self->extensions.layerCount > 0 ? dbc_alloc(dbc_scratchAllocator(), self->extensions.layerCount * sizeof(char*)) : NULL;
    if (self->extensions.layerCount > 0 && !layers) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(self->vklog, "Failed to allocate const char** scratch array for storing layers/passing to instance creation");
        goto end;
    }

    for(size_t i = 0; i < self->extensions.layerCount; i++) {
        layers[i] = self->extensions.layers[i].data;
    }

    VkApplicationInfo applicationInfo = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .apiVersion = VK_API_VERSION_1_3,
        .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
        .engineVersion = VK_MAKE_VERSION(1, 0, 0),
        .pEngineName = "DBC",
        .pApplicationName = builder->appName[0] != '\0' ? builder->appName : "DBC",
    };

    VkInstanceCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .enabledExtensionCount = totalExt,
        .ppEnabledExtensionNames = extensions,
        .enabledLayerCount = self->extensions.layerCount,
        .ppEnabledLayerNames = layers,
        .pApplicationInfo = &applicationInfo
    };

    if ((result = vkCreateInstance(&info, self->cpuAllocator, &self->instance)) != VK_SUCCESS) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(self->vklog, "Instance creation failed: {vkresult} - {code}", result, code);
        goto end;
    }

    VK_VERBOSE(self->vklog, "Instance creation successful. Extensions:");
    for(size_t i = 0; i < totalExt; i++) {
        VK_VERBOSE(self->vklog, "\t {char*}", extensions[i]);
    }

    volkLoadInstance(self->instance);

    #if DBC_DEBUG
    VkDebugUtilsMessengerCreateInfoEXT debugInfo = {
        .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
        .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
        .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
        .pfnUserCallback = debugCallback,
        .pUserData = (void*)self
    };

    if ((result = vkCreateDebugUtilsMessengerEXT(self->instance, &debugInfo, self->cpuAllocator, &self->debugMessenger)) != VK_SUCCESS) {
        VK_ERROR(self->vklog, "Failed to create debug messenger");
        return dbc_vkErrToDBCErr(result);
    }
    #endif

    self->initState = DBCVK_INIT_SURFACES;

end:
    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_vkSystemInitSurfaces(DBCVkSystem* self, DBCRenderBuilder* builder) {
    DBC_ASSERT(self->initState == DBCVK_INIT_SURFACES, "Invalid state for initting surfaces");

    ErrorCode code = ERR_SUCCESS;
    VkResult result;

    size_t windowCount = 0;

    for(size_t i = 0; i < DBC_RENDERER_MAX_TARGETS; i++) {
        if (!builder->renderTargets[i].active) { break; }
        if (builder->renderTargets[i].type == DBC_RENDERTARGET_TYPE_WINDOW) {
            windowCount++;
        }
    }


    self->windowStates = dbc_alloc(self->base.allocator, windowCount * sizeof(*self->windowStates));
    if (!self->windowStates) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(self->vklog, "Failed to allocate window state array");
        goto end;
    }

    self->windowStateCount = windowCount;
    memset(self->windowStates, 0, sizeof(*self->windowStates) * self->windowStateCount);

    size_t windex = 0;
    for(size_t i = 0; i < DBC_RENDERER_MAX_TARGETS; i++) {
        if (!builder->renderTargets[i].active) { break; }
        if (builder->renderTargets[i].type == DBC_RENDERTARGET_TYPE_WINDOW) {
            DBCVkWindowState* winstate = &self->windowStates[windex++];

            winstate->targetID = (uint32_t)i;
            winstate->window = builder->renderTargets[i].as.window;
        }
    }

    for(size_t i = 0; i < self->windowStateCount; i++) {
        DBCVkWindowState* state = &self->windowStates[i];
        DBCWindow* window = state->window;

        switch(window->parent->api) {
            #if VK_USE_PLATFORM_XLIB_KHR
            case DBC_WINDOWAPI_X11: {
                VkXlibSurfaceCreateInfoKHR info = {0};

                if ((result = vkCreateXlibSurfaceKHR(self->instance, &info, self->cpuAllocator, &state->surface))) {
                    code = dbc_vkErrToDBCErr(result);
                    VK_ERROR(self->vklog, "Failed to create Xlib surface: {vkresult} - {code}", result, code);
                    goto end;
                }
            }
            break;
            #endif

            #if VK_USE_PLATFORM_XCB_KHR
            case DBC_WINDOWAPI_XCB: {
                DBCXCBSystem* system = (DBCXCBSystem*)window->parent;
                DBCXCBWindow* xcbwindow = (DBCXCBWindow*)window;

                VkXcbSurfaceCreateInfoKHR info = {
                    .sType = VK_STRUCTURE_TYPE_XCB_SURFACE_CREATE_INFO_KHR,
                    .window = xcbwindow->window,
                    .connection = system->conn
                };

                if ((result = vkCreateXcbSurfaceKHR(self->instance, &info, self->cpuAllocator, &state->surface))) {
                    code = dbc_vkErrToDBCErr(result);
                    VK_ERROR(self->vklog, "Failed to create xcb surface: {vkresult} - {code}", result, code);
                    goto end;
                }
            }
            break;
            #endif

            #if VK_USE_PLATFORM_WAYLAND_KHR
            case DBC_WINDOWAPI_WAYLAND: {
                DBCWaylandWindowSystem* system = (DBCWaylandWindowSystem*)window->parent;
                DBCWaylandWindow* wlwindow = (DBCWaylandWindow*)window;

                VkWaylandSurfaceCreateInfoKHR info = {
                    .sType = VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR,
                    .display = system->dpy,
                    .surface = wlwindow->surf,
                };

                if ((result = vkCreateWaylandSurfaceKHR(self->instance, &info, self->cpuAllocator, &state->surface))) {
                    code = dbc_vkErrToDBCErr(result);
                    VK_ERROR(self->vklog, "Failed to create Wayland surface: {vkresult} - {code}", result, code);
                    goto end;
                }
            }
            break;
            #endif

            #if VK_USE_PLATFORM_WIN32_KHR
            case DBC_WINDOWAPI_WIN32: {

            }
            break;
            #endif

            default:
                code = ERR_NO_MATCH;
                VK_ERROR(self->vklog, "Unrecognized window type for vulkan surface creation");
                goto end;
                break;
        }
    }

    self->initState = DBCVK_INIT_PHYSDEV;

end:
    if (code != ERR_SUCCESS) {
        for(size_t i = 0; i < windowCount; i++) {
            if (self->windowStates[i].surface != VK_NULL_HANDLE) {
                vkDestroySurfaceKHR(self->instance, self->windowStates[i].surface, self->cpuAllocator);
            }
        }

        dbc_free(self->base.allocator, self->windowStates);
        self->windowStateCount = 0;
    }

    return code;
}

void dbc_vkUtilDeinitPhysdevInfo(DBCVkPhysicalDeviceInfo* self) {
    if (!self->allocator) { return; }

    dbc_free(self->allocator, self->presentModes);
    dbc_free(self->allocator, self->surfaceFormats);
}

// NOTE: Earlier stages theoretically allow for windows of mixed window APIs
// this function, however, assumes all windows must come from a single windowing API
// If this isn't the case, the surface capabilities might be kinda haywire
ErrorCode dbc_vkUtilFillPhysdevInfo(DBCVkSystem* system, VkPhysicalDevice device, DBCVkPhysicalDeviceInfo* info, const DBCRenderBuilder* builder) {
    if (system->windowStateCount <= 0) { return ERR_INVALID_STATE; }

    memset(info, 0, sizeof(*info));

    ErrorCode code = ERR_SUCCESS;

    DBC_SCRATCH_PUSH();

    info->allocator = system->base.allocator;
    info->deinit = dbc_vkUtilDeinitPhysdevInfo;
    info->device = device;

    info->graphicsFamily = info->presentFamily = UINT32_MAX;

    vkGetPhysicalDeviceProperties(info->device, &info->properties);
    vkGetPhysicalDeviceFeatures(info->device, &info->features);
    vkGetPhysicalDeviceMemoryProperties(info->device, &info->memoryProperties);

    bool found = false;
    for(size_t i = 0; i < info->memoryProperties.memoryTypeCount; i++) {
        if (info->memoryProperties.memoryTypes[i].propertyFlags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) {
            info->localHeapIndex = info->memoryProperties.memoryTypes[i].heapIndex;
            found = true;
            break;
        }
    }

    if (!found) {
        VK_WARN(system->vklog, "Failed to locate any device-local memory for device {char*}", info->properties.deviceName);
        info->score = INT32_MIN;
        goto end;
    }

    VkQueueFamilyProperties* queueFamilyProperties;
    uint32_t queueFamCount;

    vkGetPhysicalDeviceQueueFamilyProperties(info->device, &queueFamCount, NULL);

    queueFamilyProperties = dbc_alloc(dbc_scratchAllocator(), queueFamCount * sizeof(*queueFamilyProperties));
    if (!queueFamilyProperties) {
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    vkGetPhysicalDeviceQueueFamilyProperties(info->device, &queueFamCount, queueFamilyProperties);

    for(uint32_t i = 0; i < queueFamCount; i++) {
        if (info->graphicsFamily != UINT32_MAX && info->presentFamily != UINT32_MAX) { break; }

        if (queueFamilyProperties[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            info->graphicsFamily = i;
        }

        VkBool32 presentSupport = false;
        vkGetPhysicalDeviceSurfaceSupportKHR(info->device, i, system->windowStates[0].surface, &presentSupport);

        if (presentSupport) {
            info->presentFamily = i;
        }
    }

    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(info->device, system->windowStates[0].surface, &info->surfaceCapabilities);

    vkGetPhysicalDeviceSurfaceFormatsKHR(info->device, system->windowStates[0].surface, &info->surfaceFormatCount, NULL);
    if (!((info->surfaceFormats = dbc_alloc(info->allocator, info->surfaceFormatCount * sizeof(*info->surfaceFormats))))) {
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    vkGetPhysicalDeviceSurfaceFormatsKHR(info->device, system->windowStates[0].surface, &info->surfaceFormatCount, info->surfaceFormats);

    vkGetPhysicalDeviceSurfacePresentModesKHR(info->device, system->windowStates[0].surface, &info->presentModeCount, NULL);
    if (!((info->presentModes = dbc_alloc(info->allocator, info->presentModeCount * sizeof(*info->presentModes))))) {
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    vkGetPhysicalDeviceSurfacePresentModesKHR(info->device, system->windowStates[0].surface, &info->presentModeCount, info->presentModes);

    ssize_t scores[] = {
        info->properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ?
            5000 :
            builder->vulkan.requireDiscrete ? INT32_MIN : 0,
        info->properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2000 : 0,
        dbc_remapus(0, GIGABYTES(100), 0, 1000, info->memoryProperties.memoryHeaps[info->localHeapIndex].size),
        dbc_remapus(0, 128000, 0, 1000, info->properties.limits.maxImageDimension2D),
    };

    for (size_t i = 0; i < arraylen(scores); i++) {
        info->score += scores[i];
    }

    if (system->extensions.requiredDeviceCount > 0) {
        uint32_t extCount;

        vkEnumerateDeviceExtensionProperties(info->device, NULL, &extCount, NULL);

        VkExtensionProperties* properties = dbc_alloc(dbc_scratchAllocator(), extCount * sizeof(VkExtensionProperties));
        if (!properties) {
            code = ERR_ALLOC_FAIL;
            goto end;
        }

        vkEnumerateDeviceExtensionProperties(info->device, NULL, &extCount, properties);

        for(size_t i = 0; i < system->extensions.requiredDeviceCount; i++) {
            bool found = false;

            for(size_t j = 0; j < extCount; j++) {
                if (dbc_strequalStrviewPtrToC(&system->extensions.requiredDevice[i], properties[j].extensionName)) {
                    found = true;
                    break;
                }
            }

            if (!found) {
                info->score = INT32_MIN;
                VK_WARN(system->vklog, "Device {char*} does not satisfy requirement for extension {strview}", info->properties.deviceName, system->extensions.requiredDevice[i]);
                goto end;
            }
        }
    }
end:
    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_vkSystemInitPhysdev(DBCVkSystem* self, DBCRenderBuilder* builder) {
    DBC_ASSERT(self->initState == DBCVK_INIT_PHYSDEV, "Invalid state for initializing physical device");


    ErrorCode code = ERR_SUCCESS;
    VkResult result;


    DBC_SCRATCH_PUSH();

    static const char* optExt[] = {
        "VK_KHR_dynamic_rendering"
    };

    size_t optExtCount = sizeof(optExt) / sizeof(optExt[0]);

    if (!((self->extensions.optionalDevice = dbc_alloc(self->base.allocator, optExtCount * sizeof(*self->extensions.optionalDevice))))) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(self->vklog, "Failed to allocate optional device extension array");
        goto end;
    }

    if (!((self->extensions.optionalDeviceFlags = dbc_alloc(self->base.allocator, optExtCount * sizeof(*self->extensions.optionalDeviceFlags))))) {
        dbc_free(self->base.allocator, self->extensions.optionalDevice);
        VK_ERROR(self->vklog, "Failed to allocate optional device extension flag array");
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    memset(self->extensions.optionalDeviceFlags, 0, optExtCount * sizeof(*self->extensions.optionalDeviceFlags));
    self->extensions.optionalDeviceCount = optExtCount;

    for(size_t i = 0; i < optExtCount; i++) {
        self->extensions.optionalDevice[i] = dbc_strviewFromC(optExt[i]);
    }



    VkPhysicalDevice* devices;
    uint32_t devcount;

    if ((result = vkEnumeratePhysicalDevices(self->instance, &devcount, NULL))) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(self->vklog, "Failed to enumerate physical devices: {vkresult} {code}", result, code);
        goto end;
    }

    devices = dbc_alloc(dbc_scratchAllocator(), devcount * sizeof(*devices));
    if (!devices) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(self->vklog, "Failed to allocate scratch physical device array");
        goto end;
    }

    if ((result = vkEnumeratePhysicalDevices(self->instance, &devcount, devices))) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(self->vklog, "Failed to enumerate physical devices 2: {vkresult} {code}", result, code);
        goto end;
    }

    DBCVkPhysicalDeviceInfo* devInfos = dbc_alloc(dbc_scratchAllocator(), devcount * sizeof(DBCVkPhysicalDeviceInfo));
    if (!devInfos) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(self->vklog, "Failed to allocate scratch physical device info array");
        goto end;
    }

    size_t devicesChecked = 0;
    for(; devicesChecked < devcount; devicesChecked++) {
        if ((code = dbc_vkUtilFillPhysdevInfo(self, devices[devicesChecked], &devInfos[devicesChecked], builder))) {
            VK_ERROR(self->vklog, "Failed to populate physical device info: {code}", code);
            goto end;
        }

        devInfos[devicesChecked].deviceID = devicesChecked + 1;
    }

    if (builder->vulkan.deviceID != 0) {
        size_t idx = builder->vulkan.deviceID - 1;
        if (idx > devcount) {
            VK_ERROR(self->vklog, "Device ID not known: {size_t} - must be in range [1, {size_t}]", builder->vulkan.deviceID, devcount + 1);
            code = ERR_INVALID_HARDWARE_DEVICE;
            goto end;
        }

        self->physicalDeviceInfo = devInfos[idx];
        memset(&devInfos[idx], 0, sizeof(*devInfos)); // Clear the original to avoid it getting cleaned up
    }
    else {
        ssize_t highest = -1;
        int32_t maxScore = INT32_MIN;

        for(ssize_t i = 0; i < devcount; i++) {
            if (devInfos[i].score > maxScore) {
                highest = i;
                maxScore = devInfos[i].score;
            }
        }

        if (highest == -1 || maxScore < 0) {
            code = ERR_BAD_ENVIRON;
            VK_ERROR(self->vklog, "No suitable physical device found");
            goto end;
        }

        self->physicalDeviceInfo = devInfos[highest];
        memset(&devInfos[highest], 0, sizeof(*devInfos)); // Clear the original to avoid it getting cleaned up
    }



    if (self->extensions.optionalDeviceCount > 0) {
        uint32_t extCount;

        vkEnumerateDeviceExtensionProperties(self->physicalDeviceInfo.device, NULL, &extCount, NULL);

        VkExtensionProperties* properties = dbc_alloc(dbc_scratchAllocator(), extCount * sizeof(VkExtensionProperties));
        if (!properties) {
            code = ERR_ALLOC_FAIL;
            VK_ERROR(self->vklog, "Failed to allocate scratch array for device extension properties");
            goto end;
        }

        vkEnumerateDeviceExtensionProperties(self->physicalDeviceInfo.device, NULL, &extCount, properties);

        for(size_t i = 0; i < self->extensions.optionalDeviceCount; i++) {
            bool found = false;

            for(size_t j = 0; j < extCount; j++) {
                if (dbc_strequalStrviewPtrToC(&self->extensions.optionalDevice[i], properties[j].extensionName)) {
                    found = true;
                    break;
                }
            }

            self->extensions.optionalDeviceFlags[i] = found;
        }
    }






    // Now that we have a known physical device, fill in the window state infos

    for(size_t i = 0; i < self->windowStateCount; i++) {
        DBCVkWindowState* ws = &self->windowStates[i];

        ws->surfaceFormat = self->physicalDeviceInfo.surfaceFormats[0];
        for(size_t j = 0; j < self->physicalDeviceInfo.surfaceFormatCount; j++) {
            if (self->physicalDeviceInfo.surfaceFormats[j].format == VK_FORMAT_B8G8R8A8_SRGB && self->physicalDeviceInfo.surfaceFormats[j].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
                ws->surfaceFormat = self->physicalDeviceInfo.surfaceFormats[j];
                break;
            }
        }

        ws->presentMode = VK_PRESENT_MODE_FIFO_KHR;
        for(size_t j = 0; j < self->physicalDeviceInfo.presentModeCount; j++) {
            if (self->physicalDeviceInfo.presentModes[j] == VK_PRESENT_MODE_MAILBOX_KHR) {
                ws->presentMode = self->physicalDeviceInfo.presentModes[j];
                break;
            }
        }

        if (self->physicalDeviceInfo.surfaceCapabilities.currentExtent.width != UINT32_MAX) {
            ws->swapExtent = self->physicalDeviceInfo.surfaceCapabilities.currentExtent;
        }
        else {
            ws->swapExtent = (VkExtent2D){
                .width = CLAMP(ws->window->width, self->physicalDeviceInfo.surfaceCapabilities.minImageExtent.width, self->physicalDeviceInfo.surfaceCapabilities.maxImageExtent.width),
                .height = CLAMP(ws->window->height, self->physicalDeviceInfo.surfaceCapabilities.minImageExtent.height, self->physicalDeviceInfo.surfaceCapabilities.maxImageExtent.height),
            };
        }
    }


    self->initState = DBCVK_INIT_DEVICE;

end:
    if (devInfos) {
        for(size_t i = 0; i < devicesChecked; i++) {
            if (devInfos[i].deinit) { devInfos[i].deinit(&devInfos[i]); }
        }

        if (code && self->physicalDeviceInfo.deinit) {
            self->physicalDeviceInfo.deinit(&self->physicalDeviceInfo);
        }
    }

    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_vkSystemInitDevice(DBCVkSystem* self, DBCRenderBuilder* builder) {
    DBC_ASSERT(self->initState == DBCVK_INIT_DEVICE, "Invalid state for initializing device");

    ErrorCode code = ERR_SUCCESS;
    VkResult result;

    size_t queueCount = self->physicalDeviceInfo.graphicsFamily != self->physicalDeviceInfo.presentFamily ? 2 : 1;

    DBC_SCRATCH_PUSH();

    VkDeviceQueueCreateInfo* queueCreateInfos = dbc_alloc(dbc_scratchAllocator(), queueCount * sizeof(VkDeviceQueueCreateInfo));
    if (!queueCreateInfos) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(self->vklog, "Failed to allocate scratch array for device queue creation infos");
        goto end;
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
        .dynamicRendering = DBC_VK_OPTEXT_DYNAMIC_RENDERING(self)
    };

    VkPhysicalDeviceFeatures deviceFeatures = {
        .samplerAnisotropy = self->physicalDeviceInfo.features.samplerAnisotropy
    };



    size_t extensionCount = self->extensions.requiredDeviceCount;
    for(size_t i = 0; i < self->extensions.optionalDeviceCount; i++) { if (self->extensions.optionalDeviceFlags[i]) { extensionCount++; } }

    const char** extensions = dbc_alloc(dbc_scratchAllocator(), extensionCount * sizeof(char*));
    if (!extensions) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(self->vklog, "Failed to allocate scratch const char** array for device extensions/device creation");
        goto end;
    }

    for(size_t i = 0; i < extensionCount; i++) {
        if (i < self->extensions.requiredDeviceCount) {
            extensions[i] = self->extensions.requiredDevice[i].data;
        }
        else {
            extensions[i] = self->extensions.optionalDevice[i - self->extensions.requiredDeviceCount].data;
        }
    }

    size_t layerCount = self->extensions.layerCount;
    const char** layers = dbc_alloc(dbc_scratchAllocator(), layerCount * sizeof(char*));
    if (!layers) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(self->vklog, "Failed to allocate scratch const char** array for device layer/device creation");
        goto end;
    }

    for(size_t i = 0; i < layerCount; i++) {
        layers[i] = self->extensions.layers[i].data;
    }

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

    if ((result = vkCreateDevice(self->physicalDeviceInfo.device, &createInfo, self->cpuAllocator, &self->device)) != VK_SUCCESS) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(self->vklog, "Failed to create device: {vkresult} {code}", result, code);
        goto end;
    }

    vkGetDeviceQueue(self->device, self->physicalDeviceInfo.graphicsFamily, 0, &self->graphicsQueue);
    vkGetDeviceQueue(self->device, self->physicalDeviceInfo.presentFamily, 0, &self->presentQueue);

    volkLoadDevice(self->device);

    self->initState = DBCVK_INIT_ALLOCATOR;

end:
    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_vkSystemInitAllocator(DBCVkSystem* system, DBCRenderBuilder* builder) {
    DBC_ASSERT(system->initState == DBCVK_INIT_ALLOCATOR, "In an invalid state to ");

    VkResult result;
    ErrorCode code = ERR_SUCCESS;

    if (builder->vulkan.gpuAllocator) {
        DBCVkAllocator* alloc = builder->vulkan.gpuAllocator;
        alloc->parent = system;

        if (alloc->vtable.init) {
            if ((code = alloc->vtable.init(alloc))) {
                VK_ERROR(system->vklog, "User supplied allocator failed with code: {code}", code);
            }

            return code;
        }
        else {
            VK_ERROR(system->vklog, "User supplied allocator has no init method");
        }
    }

    static DBCOptPointer(* const inits[])(DBCVkSystem*) = {
        dbc_vkAllocatorVMA,
        dbc_vkAllocatorPassthrough,
        dbc_vkAllocatorFreelist,
        dbc_vkAllocatorArena
    };

    for(size_t i = 0; i < sizeof(inits) / sizeof(inits[0]); i++) {
        DBCOptPointer pointer = inits[i](system);

        if ((code = pointer.code)) {
            continue;
        }

        DBCVkAllocator* allocator = pointer.pointer;

        if ((code = allocator->vtable.init(allocator))) {
            allocator->vtable.deinit(allocator);
            VK_TRACE(system->vklog, "Allocator {size_t} failed to init with code {code}", i, code);
            continue;
        }

        system->gpuAllocator = allocator;

        break;
    }

    if (code) {
        VK_ERROR(system->vklog, "No allocator succeeded init");
        return ERR_NO_GPU_ALLOCATOR;
    }

    VkCommandPoolCreateInfo poolCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT
    };

    if ((result = vkCreateCommandPool(system->device, &poolCreateInfo, system->cpuAllocator, &system->commandPool))) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(system->vklog, "Failed to create transfer pool");
        return code;
    }

    VkCommandBufferAllocateInfo allocateInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandPool = system->commandPool,
        .commandBufferCount = 1
    };

    if ((result = vkAllocateCommandBuffers(system->device, &allocateInfo, &system->transferCommandBuffer))) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(system->vklog, "Failed to allocate transfer command buffer");
        return code;
    }

    system->initState = DBCVK_INIT_RENDERSOURCES;

    return ERR_SUCCESS;
}

ErrorCode dbc_vkSystemInitRenderSources(DBCVkSystem* system, DBCRenderBuilder* builder) {
    DBC_ASSERT(system->initState == DBCVK_INIT_RENDERSOURCES, "Invalid state for initing render sources");

    static const uint32_t DEFAULT_BUFFERING_COUNT = 2;
    static const float DEFAULT_DEPTH = 10.0f;

    VkResult result;
    ErrorCode code = ERR_SUCCESS;

    size_t srcCount = 0;
    for(size_t i = 0; i < DBC_RENDERER_MAX_SOURCES; i++) {
        if (!builder->renderSources[i].active) { break; }
        srcCount++;
    }

    DBC_SCRATCH_PUSH();

    if (!((system->renderSources = dbc_alloc(system->base.allocator, srcCount * sizeof(DBCVkRenderSource))))) {
        VK_ERROR(system->vklog, "Failed to allocate render source array");
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    memset(system->renderSources, 0, srcCount * sizeof(*system->renderSources));

    system->renderSourceCount = srcCount;


    // Loop over the targets to figure out which sources require a proper swapchain
    size_t swaps = 0;
    for(; swaps < DBC_RENDERER_MAX_TARGETS; swaps++) {
        size_t targetID = swaps;

        if (!builder->renderTargets[targetID].active) { break; }

        size_t sourceID = builder->renderTargets[targetID].sourceID;

        if (!INRANGE(sourceID, 0, system->renderSourceCount - 1)) {
            code = ERR_INVALID_STATE;
            VK_ERROR(system->vklog, "Invalid builder configuration, source ID out of range");
            goto end;
        }

        DBCVkRenderSource* src = &system->renderSources[sourceID];
        src->desiredImages = builder->renderSources[sourceID].frameBufferCount != 0 ? builder->renderSources[sourceID].frameBufferCount : DEFAULT_BUFFERING_COUNT;

        if (builder->renderSources[sourceID].allowAlpha) {
            src->flags |= DBCVK_SOURCE_FLAG_ALLOWS_ALPHA;
        }

        if (builder->renderTargets[targetID].type == DBC_RENDERTARGET_TYPE_WINDOW) {
            if (src->flags & DBCVK_SOURCE_FLAG_USES_SWAPCHAIN) {
                code = ERR_INVALID_STATE;
                VK_ERROR(system->vklog, "Invalid builder configuration, multiple windows share the same source");
                goto end;
            }

            src->flags |= (DBCVK_SOURCE_FLAG_DYNAMIC_SIZE | DBCVK_SOURCE_FLAG_USES_SWAPCHAIN);

            DBCVkWindowState* windowState = NULL;
            size_t windowIndex = 0;

            for(size_t i = 0; i < system->windowStateCount; i++) {
                if (system->windowStates[i].targetID == targetID) {
                    windowState = &system->windowStates[i];
                    windowIndex = i;
                    break;
                }
            }

            DBC_ASSERT(windowState, "Invalid builder configuration/vulkan init order, window surface not found");

            uint32_t minImages = system->physicalDeviceInfo.surfaceCapabilities.minImageCount;
            uint32_t maxImages = system->physicalDeviceInfo.surfaceCapabilities.maxImageCount;

            maxImages = MAX(maxImages, src->desiredImages);
            maxImages = MAX(maxImages, minImages);

            VkSwapchainCreateInfoKHR swapCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
                .surface = windowState->surface,
                .minImageCount = CLAMP(src->desiredImages, minImages, maxImages),
                .imageFormat = windowState->surfaceFormat.format,
                .imageColorSpace = windowState->surfaceFormat.colorSpace,
                .imageExtent = windowState->swapExtent,
                .imageArrayLayers = 1,
                .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
                .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
                .preTransform = system->physicalDeviceInfo.surfaceCapabilities.currentTransform,
                .compositeAlpha = builder->renderSources[sourceID].allowAlpha ? VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR : VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR, // Note: check the pre-multiplied flag
                .presentMode = windowState->presentMode,
                .clipped = VK_TRUE,
                .oldSwapchain = VK_NULL_HANDLE
            };

            uint32_t queueFamilyIndices[] = { system->physicalDeviceInfo.graphicsFamily, system->physicalDeviceInfo.presentFamily };
            if (queueFamilyIndices[0] != queueFamilyIndices[1]) {
                swapCreateInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
                swapCreateInfo.queueFamilyIndexCount = 2;
                swapCreateInfo.pQueueFamilyIndices = queueFamilyIndices;
            }

            if ((result = vkCreateSwapchainKHR(system->device, &swapCreateInfo, system->cpuAllocator, &src->swapchain))) {
                code = dbc_vkErrToDBCErr(result);
                VK_ERROR(system->vklog, "Failed to create swapchain for source {size_t}: {code}", sourceID, code);
                goto end;
            }

            src->windowID = windowIndex;
        }
        else {
            src->windowID = UINT32_MAX;
        }
    }



    for(size_t i = 0; i < system->renderSourceCount; i++) {
        DBCVkRenderSource* src = &system->renderSources[i];
        src->attachmentFlags = dbc_vkSourceAttachmentFromDBCSourceAttachment(builder->renderSources[i].attachments);
        src->base.parent = (DBCRenderSystem*)system;
        src->maxFrames = builder->renderSources[i].frameBufferCount != 0 ? builder->renderSources[i].frameBufferCount : DEFAULT_BUFFERING_COUNT;
        src->id = i;
        src->depth = builder->renderSources[i].depth != 0 ? builder->renderSources[i].depth : DEFAULT_DEPTH;

        DBC_ASSERT(src->attachmentFlags == DBC_ATTACHMENT_COLOR, "Non-color attachments not yet supported");

        // If it's a swapchain backed source, get the color attachments and import color format from the window state
        if (src->flags & DBCVK_SOURCE_FLAG_USES_SWAPCHAIN) {
            DBC_ASSERT(INRANGE(src->windowID, 0, system->windowStateCount - 1), "Render source marked as using a swapchain, but doesn't map to a window state");

            src->extent = system->windowStates[src->windowID].swapExtent;

            uint32_t swapchainFrameCount = 0;
            VkImage* swapchainImages = NULL;

            vkGetSwapchainImagesKHR(system->device, src->swapchain, &swapchainFrameCount, NULL);

            if (!((swapchainImages = dbc_alloc(dbc_scratchAllocator(), swapchainFrameCount * sizeof(*swapchainImages))))) {
                code = ERR_ALLOC_FAIL;
                VK_ERROR(system->vklog, "Failed to allocate scratch array for swapchain images");
                goto end;
            }

            vkGetSwapchainImagesKHR(system->device, src->swapchain, &swapchainFrameCount, swapchainImages);

            if (!((src->framebuffers = dbc_alloc(system->base.allocator, swapchainFrameCount * sizeof(*src->framebuffers))))) {
                code = ERR_ALLOC_FAIL;
                VK_ERROR(system->vklog, "Failed to allocate source framebuffer array");
                goto end;
            }

            memset(src->framebuffers, 0, swapchainFrameCount * sizeof(*src->framebuffers));
            src->framebufferCount = swapchainFrameCount;

            for(size_t j = 0; j < swapchainFrameCount; j++) {
                DBCVkFramebuffer* fb = & src->framebuffers[j];

                fb->attachmentFlags = src->attachmentFlags;
                fb->attachments[DBCVK_ATTACHMENT_COLOR_INDEX] = (DBCVkImage){ .image = swapchainImages[j] };
                fb->formats[DBCVK_ATTACHMENT_COLOR_INDEX] = system->windowStates[src->windowID].surfaceFormat.format;
            }
        }
        else {
            code = ERR_NOT_IMPLEMENTED;
            VK_ERROR(system->vklog, "Render sources not used on windows not yet implemented");
        }

        VkCommandPoolCreateInfo commandPoolCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
            .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT
        };

        if ((result = vkCreateCommandPool(system->device, &commandPoolCreateInfo, system->cpuAllocator, &src->commandPool))) {
            code = dbc_vkErrToDBCErr(result);
            VK_ERROR(system->vklog, "Failed to create source command pool: {vkresult} {code}", result, code);
            goto end;
        }


        for(size_t j = 0; j < src->framebufferCount; j++) {
            DBCVkFramebuffer* fb = & src->framebuffers[j];

            for(size_t k = 0; k < DBCVK_ATTACHMENT_COUNT; k++) {
                if (!(1u << k & fb->attachmentFlags)) {
                    continue;
                }

                VkImageAspectFlags aspectFlags;

                switch(1u << k) {
                    case DBCVK_ATTACHMENT_COLOR: aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT; break;
                    case DBCVK_ATTACHMENT_DEPTH_STENCIL: aspectFlags = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT; break;
                    default:
                        DBC_ASSERT(false, "Unhandled attachment flag in framebuffer image view creation");
                }

                VkImageViewCreateInfo createInfo = {
                    .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                    .image = fb->attachments[k].image,
                    .viewType = VK_IMAGE_VIEW_TYPE_2D,
                    .format = fb->formats[k],
                    .components = {
                        .r = VK_COMPONENT_SWIZZLE_IDENTITY,
                        .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                        .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                        .a = VK_COMPONENT_SWIZZLE_IDENTITY,
                    },
                    .subresourceRange = {
                        .aspectMask = aspectFlags,
                        .baseMipLevel = 0,
                        .levelCount = 1,
                        .baseArrayLayer = 0,
                        .layerCount = 1
                    }
                };

                if ((result = vkCreateImageView(system->device, &createInfo, system->cpuAllocator, &fb->views[k]))) {
                    code = dbc_vkErrToDBCErr(result);
                    VK_ERROR(system->vklog, "Failed to create image view of framebuffer attachment: {vkresult} {code}", result, code);
                    goto end;
                }
            }


            VkCommandBufferAllocateInfo bufferAllocateInfo = {
                .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
                .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
                .commandPool = src->commandPool,
                .commandBufferCount = 1,
            };

            if ((result = vkAllocateCommandBuffers(system->device, &bufferAllocateInfo, &fb->commandBuffer))) {
                code = dbc_vkErrToDBCErr(result);
                VK_ERROR(system->vklog, "Failed to allocate framebuffer command buffer: {vkresult} {code}", result, code);
                goto end;
            }
        }

        if (!((src->available = dbc_alloc(system->base.allocator, src->maxFrames * sizeof(*src->available))))) {
            code = ERR_ALLOC_FAIL;
            VK_ERROR(system->vklog, "Failed to allocate source available semaphore array");
            goto end;
        }

        if (!((src->finished = dbc_alloc(system->base.allocator, src->maxFrames * sizeof(*src->finished))))) {
            code = ERR_ALLOC_FAIL;
            VK_ERROR(system->vklog, "Failed to allocate source finished semaphore array");
            goto end;
        }

        if (!((src->inFlight = dbc_alloc(system->base.allocator, src->maxFrames * sizeof(*src->inFlight))))) {
            code = ERR_ALLOC_FAIL;
            VK_ERROR(system->vklog, "Failed to allocate source inFlight fence array");
            goto end;
        }

        for(size_t j = 0; j < src->maxFrames; j++) {
            VkSemaphoreCreateInfo semaphoreCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
            };

            if ((result = vkCreateSemaphore(system->device, &semaphoreCreateInfo, system->cpuAllocator, &src->available[j]))) {
                code = dbc_vkErrToDBCErr(result);
                VK_ERROR(system->vklog, "Failed to create framebuffer available semaphore: {vkresult} {code}", result, code);
                goto end;
            }

            if ((result = vkCreateSemaphore(system->device, &semaphoreCreateInfo, system->cpuAllocator, &src->finished[j]))) {
                code = dbc_vkErrToDBCErr(result);
                VK_ERROR(system->vklog, "Failed to create framebuffer finished semaphore: {vkresult} {code}", result, code);
                goto end;
            }

            VkFenceCreateInfo fenceCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
                .flags = VK_FENCE_CREATE_SIGNALED_BIT
            };

            if ((result = vkCreateFence(system->device, &fenceCreateInfo, system->cpuAllocator, &src->inFlight[j]))) {
                code = dbc_vkErrToDBCErr(result);
                VK_ERROR(system->vklog, "Failed to create framebuffer in flight fence: {vkresult} {code}", result, code);
                goto end;
            }
        }

    }

end:
    if (code) {
        for(size_t i = 0; i < swaps; i++) {
            vkDestroySwapchainKHR(system->device, system->renderSources[i].swapchain, system->cpuAllocator);
        }

        dbc_free(system->base.allocator, system->renderSources);
        system->renderSources = NULL;
        system->renderSourceCount = 0;
    }
    else {
        system->initState = DBCVK_INIT_RENDERTARGETS;
    }

    DBC_SCRATCH_POP();

    return code;
}

ErrorCode dbc_vkSystemInitRenderTargets(DBCVkSystem* self, DBCRenderBuilder* builder) {
    DBC_ASSERT(self->initState == DBCVK_INIT_RENDERTARGETS, "Invalid state for initting render targets");
    ErrorCode code = ERR_SUCCESS;

    size_t rtCount = 0;
    for(size_t i = 0; i < DBC_RENDERER_MAX_TARGETS; i++) {
        if (!builder->renderTargets[i].active) { break; }
        rtCount++;
    }

    if (!((self->renderTargets = dbc_alloc(self->base.allocator, rtCount * sizeof(DBCVkRenderTarget))))) {
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    memset(self->renderTargets, 0, rtCount * sizeof(*self->renderTargets));
    self->renderTargetCount = rtCount;

    for(size_t i = 0; i < rtCount; i++) {
        DBCVkRenderTarget* tgt = &self->renderTargets[i];

        switch(builder->renderTargets[i].type) {
            case DBC_RENDERTARGET_TYPE_WINDOW: {
                DBCWindow* window = builder->renderTargets[i].as.window;
                tgt->as.window = window;
                window->renderData = self;
                window->vtable.renderResize = dbc_vkWindowResizeCallback;
                break;
            }
            case DBC_RENDERTARGET_TYPE_MEMBUF:
                tgt->as.membuf = builder->renderTargets[i].as.membuf;
                break;
            default:
                code = ERR_NOT_IMPLEMENTED;
                goto end;
        }

        tgt->type = builder->renderTargets[i].type;
        tgt->sourceID = builder->renderTargets[i].sourceID;
    }

    self->initState = DBCVK_INIT_FINALIZE;

end:
    if (code) {
        dbc_free(self->base.allocator, self->renderTargets);
        self->renderTargetCount = 0;
    }

    return code;
}





ErrorCode dbc_vkSystemInitFinalize(DBCVkSystem* self, DBCRenderBuilder* builder) {
    DBC_ASSERT(self->initState == DBCVK_INIT_FINALIZE, "Invalid state for finalization steps");
    ErrorCode code;

    if ((code = dbc_vkStateInit(self, &self->state))) {
        goto end;
    }

    DBCRenderExtAssetTag assetTags[] = {
        {
            .type = DBC_RENDEXT_ASSET_TAG,
            .tag = dbc_static_sv("internal_square")
        },
        {
            .type = DBC_RENDEXT_ASSET_TAG,
            .tag = dbc_static_sv("internal_cube")
        },
        {
            .type = DBC_RENDEXT_ASSET_TAG,
            .tag = dbc_static_sv("internal_textpush")
        },
        {
            .type = DBC_RENDEXT_ASSET_TAG,
            .tag = dbc_static_sv("internal_textmesh")
        },
        {
            .type = DBC_RENDEXT_ASSET_TAG,
            .tag = dbc_static_sv("internal_9slice")
        },
    };


    DBCCmdShaderCreate internalShaders[] = {
        {
            .type = DBC_CMD_SHADER_CREATE,
            .extension = &assetTags[0],
            .data = {
                .metadata = {
                    .inputTopology = DBC_SHADER_INPUT_TOPO_TRIANGLE_STRIP,
                },
                .stages = {
                    {
                        .type = DBC_SHADER_STAGE_VERTEX,
                        .language = DBC_SHADER_LANG_SPV,
                        .as.binary = {
                            .data = squareVertex,
                            .len = squareVertexLength,
                        }
                    },
                    {
                        .type = DBC_SHADER_STAGE_FRAGMENT,
                        .language = DBC_SHADER_LANG_SPV,
                        .as.binary = {
                            .data = squareFragment,
                            .len = squareFragmentLength,
                        }
                    }
                }
            }
        },
        {
            .type = DBC_CMD_SHADER_CREATE,
            .extension = &assetTags[1],
            .data = {
                .stages = {
                    {
                        .type = DBC_SHADER_STAGE_VERTEX,
                        .language = DBC_SHADER_LANG_SPV,
                        .as.binary = {
                            .data = cubeVertex,
                            .len = cubeVertexLength,
                        }
                    },
                    {
                        .type = DBC_SHADER_STAGE_FRAGMENT,
                        .language = DBC_SHADER_LANG_SPV,
                        .as.binary = {
                            .data = cubeFragment,
                            .len = cubeFragmentLength,
                        }
                    }
                }
            }
        },
        {
            .type = DBC_CMD_SHADER_CREATE,
            .extension = &assetTags[2],
            .data =  {
                .metadata = {
                    .inputTopology = DBC_SHADER_INPUT_TOPO_TRIANGLE_STRIP,
                },
                .stages = {
                    {
                        .type = DBC_SHADER_STAGE_VERTEX,
                        .language = DBC_SHADER_LANG_SPV,
                        .as.binary = {
                            .data = textpushVertex,
                            .len = textpushVertexLength,
                        }
                    },
                    {
                        .type = DBC_SHADER_STAGE_FRAGMENT,
                        .language = DBC_SHADER_LANG_SPV,
                        .as.binary = {
                            .data = textpushFragment,
                            .len = textpushFragmentLength,
                        }
                    }
                }
            }
        },
        {
            .type = DBC_CMD_SHADER_CREATE,
            .extension = &assetTags[3],
            .data = {
                .stages = {
                    {
                        .type = DBC_SHADER_STAGE_VERTEX,
                        .language = DBC_SHADER_LANG_SPV,
                        .as.binary = {
                            .data = textmeshVertex,
                            .len = textmeshVertexLength,
                        }
                    },
                    {
                        .type = DBC_SHADER_STAGE_FRAGMENT,
                        .language = DBC_SHADER_LANG_SPV,
                        .as.binary = {
                            .data = textmeshFragment,
                            .len = textmeshFragmentLength,
                        }
                    }
                }
            }
        },
        {
            .type = DBC_CMD_SHADER_CREATE,
            .extension = &assetTags[4],
            .data = {
                .stages = {
                    {
                        .type = DBC_SHADER_STAGE_VERTEX,
                        .language = DBC_SHADER_LANG_SPV,
                        .as.binary = {
                            .data = ninesliceVertex,
                            .len = ninesliceVertexLength,
                        }
                    },
                    {
                        .type = DBC_SHADER_STAGE_FRAGMENT,
                        .language = DBC_SHADER_LANG_SPV,
                        .as.binary = {
                            .data = ninesliceFragment,
                            .len = ninesliceFragmentLength,
                        }
                    }
                }
            }
        }
    };

    static_assert(
        arraylen(internalShaders) == arraylen(self->assets.internalMaterials),
        "Incorrect size of vksystem.assets.internalMaterials"
    );

    for(size_t i = 0; i < arraylen(internalShaders); i++) {
        if ((code = self->base.vtable.submit((DBCRenderSystem*)self, NULL, (DBCRenderCommand*)&internalShaders[i]))) {
            return code;
        }

        DBCCmdMaterialCreate internalMaterial = {
            .type = DBC_CMD_MATERIAL_CREATE,
            .extension = &assetTags[i],
            .shader = internalShaders[i].handleOut
        };

        if ((code = self->base.vtable.submit((DBCRenderSystem*)self, NULL, (DBCRenderCommand*)&internalMaterial))) {
            return code;
        }

        self->assets.internalMaterials[i] = internalMaterial.handleOut;
    }

    VkDescriptorSetLayoutBinding bindings[] = {
        {
            .binding = 1,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .stageFlags = VK_SHADER_STAGE_ALL,
        }
    };

    VkDescriptorSetLayoutCreateInfo layoutCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = arraylen(bindings),
        .pBindings = bindings
    };

    VkResult result;
    if ((result = vkCreateDescriptorSetLayout(self->device, &layoutCreateInfo, self->cpuAllocator, &self->fontTextureDescriptorLayout))) {
        return dbc_vkErrToDBCErr(result);
    }

    VK_INFO(self->vklog, "Selected GPU:");
    VK_INFO(self->vklog, "    Name: {char*}", self->physicalDeviceInfo.properties.deviceName);
    VK_INFO(self->vklog, "    VRAM: {bytes}", self->physicalDeviceInfo.memoryProperties.memoryHeaps[self->physicalDeviceInfo.localHeapIndex].size);
    VK_INFO(self->vklog, "    Max Allocs: {uint32_t}", self->physicalDeviceInfo.properties.limits.maxMemoryAllocationCount);
    VK_INFO(self->vklog, "    Buffer/Img Granularity: {bytes}", self->physicalDeviceInfo.properties.limits.bufferImageGranularity);
    VK_INFO(self->vklog, "    Max Tex Dim: {uint32_t}", self->physicalDeviceInfo.properties.limits.maxImageDimension2D);
    VK_INFO(self->vklog, "    Max Push Size: {uint32_t}", self->physicalDeviceInfo.properties.limits.maxPushConstantsSize);

    self->initState = DBCVK_INIT_DONE;
end:
    return code;
}

ErrorCode dbc_vkSystemInit(DBCVkSystem* self, DBCRenderBuilder* builder) {
    switch(self->initState) {
        case DBCVK_INIT_UNINIT: return dbc_vkSystemInitBase(self, builder);
        case DBCVK_INIT_EXTENSIONS: return dbc_vkSystemInitExtensions(self, builder);
        case DBCVK_INIT_INSTANCE: return dbc_vkSystemInitInstance(self, builder);
        case DBCVK_INIT_SURFACES: return dbc_vkSystemInitSurfaces(self, builder);
        case DBCVK_INIT_PHYSDEV: return dbc_vkSystemInitPhysdev(self, builder);
        case DBCVK_INIT_DEVICE: return dbc_vkSystemInitDevice(self, builder);
        case DBCVK_INIT_ALLOCATOR: return dbc_vkSystemInitAllocator(self, builder);
        case DBCVK_INIT_RENDERSOURCES: return dbc_vkSystemInitRenderSources(self, builder);
        case DBCVK_INIT_RENDERTARGETS: return dbc_vkSystemInitRenderTargets(self, builder);
        case DBCVK_INIT_FINALIZE: return dbc_vkSystemInitFinalize(self, builder);
        default:
            DBC_ERROR("Unrecognized state in vulkan init pump");
            return ERR_UNHANDLED_CASE;
    }

    return ERR_UNREACHABLE;
}

ErrorCode dbc_vkSystemInitPump(DBCRenderSystem* s, DBCRenderBuilder* builder) {
    DBCVkSystem* self = (DBCVkSystem*)s;
    ErrorCode code = ERR_SUCCESS;

    while(code == ERR_SUCCESS && self->initState != DBCVK_INIT_DONE) {
        code = dbc_vkSystemInit(self, builder);
    }

    if (code) {
        DBC_ERROR("Vulkan init failure: {code}", code);
    }

    return code;
}

void dbc_vkSystemDeinit(DBCRenderSystem* s) {
    DBCVkSystem* self = (DBCVkSystem*)s;

    vkDeviceWaitIdle(self->device);

    dbc_vkStateDeinit(self, &self->state);

    vkDestroyDescriptorSetLayout(self->device, self->fontTextureDescriptorLayout, self->cpuAllocator);

    // Asset cleanup
    foreach(DBCVkMaterial*, material, &self->assets.materials) {
        dbc_vkMaterialDestroy(self, material);
    }

    foreach(DBCVkShader*, shader, &self->assets.shaders) {
        dbc_vkShaderDestroy(self, shader);
    }

    foreach(DBCVkTexture*, texture, &self->assets.textures) {
        dbc_vkTextureDestroy(self, texture);
    }

    foreach(DBCVkMesh*, mesh, &self->assets.meshes) {
        dbc_vkMeshDestroy(self, mesh);
    }

    foreach(DBCVkFont*, font, &self->assets.fonts) {
        dbc_vkFontDestroy(self, font);
    }

    foreach(DBCVkText*, text, &self->assets.textBuffers) {
        dbc_vkTextDestroy(self, text);
    }

    dbc_stableArrayDeinit(&self->assets.materials);
    dbc_stableArrayDeinit(&self->assets.meshes);
    dbc_stableArrayDeinit(&self->assets.textures);
    dbc_stableArrayDeinit(&self->assets.shaders);
    dbc_stableArrayDeinit(&self->assets.fonts);
    dbc_stableArrayDeinit(&self->assets.textBuffers);

    foreach(DBCVkDescriptorPool*, pool, &self->descriptorPools) {
        if (pool->used > 0) {
            VK_WARN(self->vklog, "Pool has unreleased descriptor sets. Cleaning up anyway, but indicates a logic error creating a set leak");
        }

        vkDestroyDescriptorPool(self->device, pool->pool, self->cpuAllocator);
    }

    dbc_arrayDeinit(&self->descriptorPools);

    // Render Target cleanup
    for(size_t i = 0; i < self->renderTargetCount; i++) {
        if (self->renderTargets[i].type == DBC_RENDERTARGET_TYPE_WINDOW) {
            DBCWindow* window = self->renderTargets[i].as.window;
            window->vtable.renderResize = NULL;
            window->renderData = NULL;
        }
    }

    dbc_free(self->base.allocator, self->renderTargets);
    self->renderTargets = NULL;
    self->renderTargetCount = 0;

    // Render Source cleanup
     for(size_t i = 0; i < self->renderSourceCount; i++) {
        DBCVkRenderSource* src = &self->renderSources[i];

        for(size_t j = 0; j < src->framebufferCount; j++) {
            DBCVkFramebuffer* fb = &src->framebuffers[j];

            vkFreeCommandBuffers(self->device, src->commandPool, 1, &fb->commandBuffer);

            for(size_t k = 0; k < DBCVK_ATTACHMENT_COUNT; k++) {
                DBCVkSourceAttachments flag = (1u << k);

                if (flag & fb->attachmentFlags) {

                    // Don't destroy color attachments from swapchains
                    if (flag != DBCVK_ATTACHMENT_COLOR || !(src->flags & DBCVK_SOURCE_FLAG_USES_SWAPCHAIN)) {
                        dbc_vkFreeImage(self->gpuAllocator, &fb->attachments[i]);
                    }

                    vkDestroyImageView(self->device, fb->views[k], self->cpuAllocator);
                }
            }

        }

        if (src->swapchain != VK_NULL_HANDLE) {
            vkDestroySwapchainKHR(self->device, src->swapchain, self->cpuAllocator);
            src->swapchain = VK_NULL_HANDLE;
        }

        vkDestroyCommandPool(self->device, src->commandPool, self->cpuAllocator);

        for(size_t j = 0; j < src->maxFrames; j++) {
            vkDestroySemaphore(self->device, src->available[j], self->cpuAllocator);
            vkDestroySemaphore(self->device, src->finished[j], self->cpuAllocator);
            vkDestroyFence(self->device, src->inFlight[j], self->cpuAllocator);
        }

        dbc_free(self->base.allocator, src->framebuffers);
        dbc_free(self->base.allocator, src->available);
        dbc_free(self->base.allocator, src->finished);
        dbc_free(self->base.allocator, src->inFlight);

        memset(src, 0, sizeof(*src));
    }

    dbc_free(self->base.allocator, self->renderSources);
    self->renderSources = NULL;
    self->renderSourceCount = 0;

    // Allocator cleanup
    dbc_vkFreeBuffer(self->gpuAllocator, &self->transferBuffer);
    vkDestroyCommandPool(self->device, self->commandPool, self->cpuAllocator);

    if (self->gpuAllocator->vtable.deinit) {
        self->gpuAllocator->vtable.deinit(self->gpuAllocator);
    }

    self->gpuAllocator = NULL;

    // Device cleanup
    vkDestroyDevice(self->device, self->cpuAllocator);
    self->device = VK_NULL_HANDLE;
    self->graphicsQueue = VK_NULL_HANDLE;
    self->presentQueue = VK_NULL_HANDLE;

    // Physical Device cleanup
    self->physicalDeviceInfo.deinit(&self->physicalDeviceInfo);
    memset(&self->physicalDeviceInfo, 0, sizeof(self->physicalDeviceInfo));

    // Surface cleanup
    for(size_t i = 0; i < self->windowStateCount; i++) {
        if (self->windowStates[i].surface) {
            vkDestroySurfaceKHR(self->instance, self->windowStates[i].surface, self->cpuAllocator);
        }
    }

    dbc_free(self->base.allocator, self->windowStates);
    self->windowStates = NULL;
    self->windowStateCount = 0;

    // Instance cleanup
    #if DBC_DEBUG
    vkDestroyDebugUtilsMessengerEXT(self->instance, self->debugMessenger, self->cpuAllocator);
    self->debugMessenger = VK_NULL_HANDLE;
    #endif

    vkDestroyInstance(self->instance, self->cpuAllocator);
    self->instance = VK_NULL_HANDLE;


    // Extension cleanup
    dbc_free(self->base.allocator, self->extensions.layers);
    dbc_free(self->base.allocator, self->extensions.requiredInstance);
    dbc_free(self->base.allocator, self->extensions.optionalInstance);
    dbc_free(self->base.allocator, self->extensions.requiredDevice);
    dbc_free(self->base.allocator, self->extensions.optionalDevice);
    dbc_free(self->base.allocator, self->extensions.optionalDeviceFlags);
    memset(&self->extensions, 0, sizeof(self->extensions));

    self->initState = DBCVK_INIT_UNINIT;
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


DBCVkDescriptorSetArray* dbc_vkAllocateDescriptors(DBCVkSystem* system, const VkDescriptorSetAllocateInfo* infoOrig) {
    if (infoOrig->descriptorSetCount > DBCVK_DESCRIPTOR_POOL_CAPACITY) {
        VK_ERROR(system->vklog, "Attempted to allocate more than {uint32_t} descriptors", DBCVK_DESCRIPTOR_POOL_CAPACITY);
        return NULL;
    }

    VkDescriptorSetAllocateInfo info = *infoOrig;

    ErrorCode code = ERR_SUCCESS;
    VkResult result;

    DBCVkDescriptorSetArray* descSet = dbc_alloc(system->base.allocator, sizeof(DBCVkDescriptorSetArray));
    if (!descSet) {
        VK_ERROR(system->vklog, "Failed to allocate descriptor sets");
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    memset(descSet, 0, sizeof(*descSet));
    descSet->allocator = system->base.allocator;

    descSet->sets = dbc_alloc(descSet->allocator, info.descriptorSetCount * sizeof(VkDescriptorSet));
    if (!descSet->sets) {
        VK_ERROR(system->vklog, "Failed to allocate descriptor set array");
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    memset(descSet->sets, 0, info.descriptorSetCount * sizeof(*descSet->sets));
    descSet->setCount = info.descriptorSetCount;

    for(uint32_t i = 0; i < system->descriptorPools.size; i++) {
        DBCVkDescriptorPool* pool = dbc_arrayAt(&system->descriptorPools, i);
        if (pool->available >= info.descriptorSetCount) {
            pool->used += info.descriptorSetCount;
            pool->available -= info.descriptorSetCount;

            descSet->poolID = i;
            info.descriptorPool = pool->pool;

            result = vkAllocateDescriptorSets(system->device, &info, descSet->sets);
            if (result != VK_SUCCESS) {
                code = dbc_vkErrToDBCErr(result);
                VK_ERROR(system->vklog, "Failed to execute vulkan descriptor set allocation call: {vkresult} - {code}", result, code);
                goto end;
            }

            goto end;
        }
    }

    DBCVkDescriptorPool newPool = {
        .used = 0,
        .available = DBCVK_DESCRIPTOR_POOL_CAPACITY,
        .totalAvailable = DBCVK_DESCRIPTOR_POOL_CAPACITY
    };

    VkDescriptorPoolSize poolSizes[] = {
        {
            .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .descriptorCount = DBCVK_SHADER_MAX_DESCRIPTOR_SETS * DBCVK_DESCRIPTOR_POOL_CAPACITY,
        },
        {
            .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .descriptorCount = DBCVK_MATERIAL_MAX_TEXTURES * DBCVK_DESCRIPTOR_POOL_CAPACITY
        }
    };

    VkDescriptorPoolCreateInfo createInfo = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets = DBCVK_SHADER_MAX_DESCRIPTOR_SETS * DBCVK_DESCRIPTOR_POOL_CAPACITY,
        .poolSizeCount = sizeof(poolSizes) / sizeof(poolSizes[0]),
        .pPoolSizes = poolSizes
    };

    if ((result = vkCreateDescriptorPool(system->device, &createInfo, system->cpuAllocator, &newPool.pool))) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(system->vklog, "Failed to create descriptor pool: {vkresult} - {code}", result, code);
        goto end;
    }

    if ((code = dbc_arrayPush(&system->descriptorPools, &newPool))) {
        VK_ERROR(system->vklog, "Failed to push new descriptor pool to array: {code}", code);
        goto end;
    }

    for(uint32_t i = 0; i < system->descriptorPools.size; i++) {
        DBCVkDescriptorPool* pool = dbc_arrayAt(&system->descriptorPools, i);
        if (pool->available >= info.descriptorSetCount) {
            pool->used += info.descriptorSetCount;
            pool->available -= info.descriptorSetCount;

            descSet->poolID = i;
            info.descriptorPool = pool->pool;

            result = vkAllocateDescriptorSets(system->device, &info, descSet->sets);
            if (result != VK_SUCCESS) {
                code = dbc_vkErrToDBCErr(result);
                VK_ERROR(system->vklog, "Failed to execute vulkan descriptor set allocation call: {vkresult} - {code}", result, code);
                goto end;
            }

            goto end;
        }
    }

end:
    if (code) {
        if (descSet) {
            dbc_vkFreeDescriptors(system, descSet);
        }
    }

    return code ? NULL : descSet;
}

void dbc_vkFreeDescriptors(DBCVkSystem* system, DBCVkDescriptorSetArray* descSets) {
    if (!descSets || !system) { return; }

    DBCVkDescriptorPool* pool = dbc_arrayAt(&system->descriptorPools, descSets->poolID);
    if (pool && pool->used > 0) {
        pool->used -= descSets->setCount;

        if (pool->used == 0) {
            vkResetDescriptorPool(system->device, pool->pool, 0);
            pool->available = pool->totalAvailable;
        }
    }

    if (descSets->allocator && descSets->sets) {
        dbc_free(descSets->allocator, descSets->sets);
    }

    if (descSets->allocator) {
        dbc_free(descSets->allocator, descSets);
    }
}




void* dbc_vkResourceGet(DBCVkSystem* system, DBCResourceHandle compositeHandle) {
    DBCStableArray* array;

    switch (dbc_resourceGetType(compositeHandle)) {
        case DBC_RESOURCE_TYPE_SHADER: array = &system->assets.shaders; break;
        case DBC_RESOURCE_TYPE_TEXTURE: array = &system->assets.textures; break;
        case DBC_RESOURCE_TYPE_MESH: array = &system->assets.meshes; break;
        case DBC_RESOURCE_TYPE_MATERIAL: array = &system->assets.materials; break;
        case DBC_RESOURCE_TYPE_FONT: array = &system->assets.fonts; break;
        case DBC_RESOURCE_TYPE_TEXT_BUFFER: array = &system->assets.textBuffers; break;
        default:
            VK_ERROR(system->vklog, "Unknown asset type: {uint8_t}", dbc_resourceGetType(compositeHandle));
            return NULL;
    }

    return dbc_stableArrayAt(array, dbc_resourceBaseHandle(compositeHandle));
}

ErrorCode dbc_vkResourceCreate(DBCVkSystem* system, DBCResourceHandle compositeHandle, void* object) {
    DBCStableArray* array;

    switch (dbc_resourceGetType(compositeHandle)) {
        case DBC_RESOURCE_TYPE_SHADER: array = &system->assets.shaders; break;
        case DBC_RESOURCE_TYPE_TEXTURE: array = &system->assets.textures; break;
        case DBC_RESOURCE_TYPE_MESH: array = &system->assets.meshes; break;
        case DBC_RESOURCE_TYPE_MATERIAL: array = &system->assets.materials; break;
        case DBC_RESOURCE_TYPE_FONT: array = &system->assets.fonts; break;
        case DBC_RESOURCE_TYPE_TEXT_BUFFER: array = &system->assets.textBuffers; break;
        default: return ERR_UNHANDLED_CASE;
    }

    ErrorCode code = ERR_SUCCESS;

    try(dbc_stableArrayInsert(array, dbc_resourceBaseHandle(compositeHandle), object)) {
        return code;
    }

    DBCVkResource* rsrc = dbc_stableArrayAt(array, dbc_resourceBaseHandle(compositeHandle));
    DBC_ASSERT(rsrc, "Container didn't have object after successful insertion?");

    rsrc->handle = compositeHandle;
    return ERR_SUCCESS;
}

ErrorCode dbc_vkResourceDestroy(DBCVkSystem* system, DBCResourceHandle compositeHandle) {

    switch (dbc_resourceGetType(compositeHandle)) {
        case DBC_RESOURCE_TYPE_SHADER: {
            DBCVkShader* shader = dbc_stableArrayAt(&system->assets.shaders, dbc_resourceBaseHandle(compositeHandle));
        } break;
        case DBC_RESOURCE_TYPE_TEXTURE: {
            DBCVkTexture* texture = dbc_stableArrayAt(&system->assets.textures, dbc_resourceBaseHandle(compositeHandle));
        } break;
        case DBC_RESOURCE_TYPE_MESH: {
            DBCVkMesh* mesh = dbc_stableArrayAt(&system->assets.meshes, dbc_resourceBaseHandle(compositeHandle));
        } break;
        case DBC_RESOURCE_TYPE_MATERIAL: {
            DBCVkMaterial* material = dbc_stableArrayAt(&system->assets.materials, dbc_resourceBaseHandle(compositeHandle));
        } break;
        case DBC_RESOURCE_TYPE_FONT: {
            DBCVkFont* font = dbc_stableArrayAt(&system->assets.fonts, dbc_resourceBaseHandle(compositeHandle));
        } break;
        case DBC_RESOURCE_TYPE_TEXT_BUFFER: {
            DBCVkText* text = dbc_stableArrayAt(&system->assets.textBuffers, dbc_resourceBaseHandle(compositeHandle));
        } break;
        default:
            return ERR_UNHANDLED_CASE;
    }
}

/*
ErrorCode dbc_vkQueueDeletion(DBCVkSystem* system, DBCResourceHandle handle, uint64_t frame) {

}

ErrorCode dbc_vkQueueProcess(DBCVkSystem* system) {
}
*/
