#include "dbc/render/vulkan/vkextensionmanager.h"

#include "dbc/core/allocator.h"
#include "dbc/render/vulkan/vkrenderer.h"

static const char* requiredInstanceExtensions[] = {
    VK_KHR_SURFACE_EXTENSION_NAME,

    #if DBC_DEBUG
    VK_EXT_DEBUG_UTILS_EXTENSION_NAME,
    #endif

};

static const char* requiredDeviceExtensions[] = {
    VK_KHR_SWAPCHAIN_EXTENSION_NAME,
};

static const char* validationLayers[] = {
    "VK_LAYER_KHRONOS_validation"
};

const char* optionalDeviceExtensions[] = {
    "VK_KHR_dynamic_rendering"
};

bool optionalDeviceExtensionsPresent[] = {
    false
};


static VkExtensionFunction VK_KHR_dynamic_rendering_functions[] = {
    { (PFN_vkVoidFunction*)&vkCmdBeginRendering, "vkCmdBeginRendering" },
    { (PFN_vkVoidFunction*)&vkCmdEndRendering, "vkCmdEndRendering" }
};

static VkExtensionFunctionList extensionFunctions[] = {
    {
        .count = 2,
        .functions = VK_KHR_dynamic_rendering_functions
    }
};

static ErrorCode __dbc_vkextPushRequiredInstanceExtension(VkExtensionManager* self, const char* name) {
    PARAM_CHECK(name, return ERR_ILLEGAL_PARAMS; )

    const char** new = dbc_realloc(self->parent->alloc, self->requiredInstanceExtensions, (self->requiredInstanceExtensionCount + 1) * sizeof(char*));
    if (!new) { return ERR_ALLOC_FAIL; }

    new[self->requiredInstanceExtensionCount++] = name;
    self->requiredInstanceExtensions = new;
    return ERR_SUCCESS;
}

static ErrorCode __dbc_vkextEnumerateLayers(VkExtensionManager* self, uint32_t* count, const char** layersOut) {
    if (count) { *count = self->requiredLayerCount; }
    if (layersOut) {
        memcpy(layersOut, self->requiredLayers, self->requiredLayerCount * sizeof(char*));
    }
    return ERR_SUCCESS;
}

static ErrorCode __dbc_vkextEnumerateInstanceExtensions(VkExtensionManager* self, uint32_t* count, const char** extOut) {
    if (count) { *count = self->requiredInstanceExtensionCount; }
    if (extOut) {
        memcpy(extOut, self->requiredInstanceExtensions, self->requiredInstanceExtensionCount * sizeof(char*));
    }
    return ERR_SUCCESS;
}

static ErrorCode __dbc_vkextEnumerateDeviceExtensions(VkExtensionManager* self, uint32_t* count, const char** extOut) {
    uint32_t total = self->requiredDeviceExtensionCount;
    for(size_t i = 0; i < self->optionalDeviceExtensionCount; i++) {
        if (self->optionalDeviceExtensionSupport[i]) {
            total++;
        }
    }

    if (count) { *count = total; }

    if (extOut) {
        memcpy(extOut, self->requiredDeviceExtensions, self->requiredInstanceExtensionCount * sizeof(char*));

        uint32_t writeLoc = self->requiredDeviceExtensionCount;
        for(size_t i = 0; i < self->optionalDeviceExtensionCount; i++) {
            if (self->optionalDeviceExtensionSupport[i]) {
                extOut[writeLoc++] = optionalDeviceExtensions[i];
            }
        }
    }

    return ERR_SUCCESS;
}

static ErrorCode __dbc_vkextValidateInstanceExtensions(VkExtensionManager* self) {
    ErrorCode code = ERR_SUCCESS;

    VkExtensionProperties* extensions;
    uint32_t extensionCount = 0;
    vkEnumerateInstanceExtensionProperties(NULL, &extensionCount, NULL);

    DBC_SCRATCH_PUSH();
    extensions = dbc_alloc(dbc_scratchAllocator(), extensionCount * sizeof(*extensions));
    vkEnumerateInstanceExtensionProperties(NULL, &extensionCount, extensions);

    for(size_t i = 0; i < self->requiredInstanceExtensionCount; i++) {
        bool found = false;

        if (!self->requiredInstanceExtensions[i]) {
            DBC_FATAL("VkExtensionManager required instance extension {size_t} is null", i);
            DBC_ASSERT(false, "assertion trip");
        }

        for(size_t j = 0; j < extensionCount; j++) {
            DBC_ASSERT(extensions[j].extensionName, "Vulkan supplied a null extension");

            if (dbc_strequalCToC(extensions[j].extensionName, self->requiredInstanceExtensions[i])) {
                found = true;
                break;
            }
        }

        if (!found) {
            code = ERR_NO_MATCH;
            break;
        }
    }

    DBC_SCRATCH_POP();
    return code;
}

static ErrorCode __dbc_vkextValidateLayers(VkExtensionManager* self) {
    if (self->requiredLayerCount == 0) { return ERR_SUCCESS; }

    ErrorCode code = ERR_SUCCESS;

    uint32_t layerCount;
    vkEnumerateInstanceLayerProperties(&layerCount, NULL);

    DBC_SCRATCH_PUSH();
    VkLayerProperties* props = dbc_alloc(dbc_scratchAllocator(), layerCount * sizeof(VkLayerProperties));
    vkEnumerateInstanceLayerProperties(&layerCount, props);

    for(size_t i = 0; i < self->requiredLayerCount; i++) {
        const char* layerName = self->requiredLayers[i];
        bool found = false;

        for(size_t j = 0; j < layerCount; j++) {
            if (dbc_strequalCToC(layerName, props[j].layerName)) {
                found = true;
            }
        }

        if (!found) {
            code = ERR_NO_MATCH;
            break;
        }
    }

    DBC_SCRATCH_POP();
    return code;
}

static ErrorCode __dbc_vkextValidateRequiredDeviceExtensions(VkExtensionManager* self, VkPhysicalDeviceInfo* info) {
    ErrorCode code = ERR_SUCCESS;

    uint32_t extCount;
    vkEnumerateDeviceExtensionProperties(info->dev, NULL, &extCount, NULL);

    DBC_SCRATCH_PUSH();
    VkExtensionProperties* props = dbc_alloc(dbc_scratchAllocator(), extCount * sizeof(VkExtensionProperties));
    vkEnumerateDeviceExtensionProperties(info->dev, NULL, &extCount, props);

    for(size_t i = 0; i < self->requiredDeviceExtensionCount; i++) {
        bool found = false;

        for (size_t j = 0; j < extCount; j++) {
            if (dbc_strequalCToC(self->requiredDeviceExtensions[i], props[j].extensionName)) {
                found = true;
                break;
            }
        }

        if (!found) {
            code = ERR_NO_MATCH;
            break;
        }
    }

    DBC_SCRATCH_POP();
    return code;
}

static ErrorCode __dbc_vkextValidateOptionalDeviceExtensions(VkExtensionManager* self, VkPhysicalDeviceInfo* info) {
    ErrorCode code = ERR_SUCCESS;

    uint32_t extCount;
    vkEnumerateDeviceExtensionProperties(info->dev, NULL, &extCount, NULL);

    DBC_SCRATCH_PUSH();
    VkExtensionProperties* props = dbc_alloc(dbc_scratchAllocator(), extCount * sizeof(VkExtensionProperties));
    vkEnumerateDeviceExtensionProperties(info->dev, NULL, &extCount, props);

    for(size_t i = 0; i < self->optionalDeviceExtensionCount; i++) {
        bool found = false;

        for (size_t j = 0; j < extCount; j++) {
            if (dbc_strequalCToC(self->optionalDeviceExtensions[i], props[j].extensionName)) {
                found = true;
                break;
            }
        }

        self->optionalDeviceExtensionSupport[i] = found;

    }

    DBC_SCRATCH_POP();
    return code;
}

static ErrorCode __dbc_vkextLoadOptionalDeviceExtensions(VkExtensionManager* self) {
    return ERR_SUCCESS; // I think volk should handle this

    for(size_t i = 0; i < self->optionalDeviceExtensionCount; i++) {
        if (!self->optionalDeviceExtensionSupport[i]) { continue; }

        VkExtensionFunctionList* funclist = &self->optionalDeviceExtensionFunctionList[i];

        bool loadedAll = true;

        for(size_t j = 0; j < funclist->count; j++) {
            VkExtensionFunction* fun = &funclist->functions[j];

            PFN_vkVoidFunction existingFunc = *fun->func;
            if (existingFunc) {
                dbc_logWrite(self->parent->vklog, DBC_LOGLEVEL_VERBOSE, "Extension {char*} requested {char*}, but it's already loaded", self->optionalDeviceExtensions[i], fun->name);
                continue;
            }

            PFN_vkVoidFunction funcptr = vkGetDeviceProcAddr(self->parent->global.device, fun->name);

            if (!funcptr) {
                funcptr = vkGetInstanceProcAddr(self->parent->global.instance, fun->name);
            }

            if (!funcptr) {
                loadedAll = false;
                dbc_logWrite(self->parent->vklog, DBC_LOGLEVEL_WARN, "Device reported that {char*} is supported, but failed to load {char*}", self->optionalDeviceExtensions[i], fun->name);
            }

            *fun->func = funcptr;
        }

        self->optionalDeviceExtensionSupport[i] = loadedAll;

        dbc_logWrite(self->parent->vklog, DBC_LOGLEVEL_VERBOSE, "Optional Ext status: {char*} - {bool}", self->optionalDeviceExtensions[i], self->optionalDeviceExtensionSupport[i]);
    }

    return ERR_SUCCESS;
}

void dbc_vkextDeinit(VkExtensionManager* self) {
    dbc_free(self->parent->alloc, self->requiredInstanceExtensions);
}

ErrorCode dbc_vkExtensionManagerInit(VkRenderer* renderer, VkExtensionManager* managerOut) {
    PARAM_CHECK(renderer && managerOut, return ERR_ILLEGAL_PARAMS; )

    memset(managerOut, 0, sizeof(*managerOut));

    managerOut->parent = renderer;

    size_t reqInstExtCt = sizeof(requiredInstanceExtensions) / sizeof(requiredInstanceExtensions[0]);

    managerOut->requiredInstanceExtensionCount = reqInstExtCt;
    managerOut->requiredInstanceExtensions = dbc_alloc(renderer->alloc, reqInstExtCt * sizeof(char*));
    if (!managerOut->requiredInstanceExtensions) { return ERR_ALLOC_FAIL; }

    memcpy(managerOut->requiredInstanceExtensions, requiredInstanceExtensions, reqInstExtCt * sizeof(char*));

    managerOut->requiredDeviceExtensions = requiredDeviceExtensions;
    managerOut->requiredDeviceExtensionCount = sizeof(requiredDeviceExtensions) / sizeof(requiredDeviceExtensions[0]);

    #if DBC_DEBUG
    managerOut->requiredLayers = validationLayers;
    managerOut->requiredLayerCount = sizeof(validationLayers) / sizeof(validationLayers[0]);
    #endif

    managerOut->optionalDeviceExtensions = optionalDeviceExtensions;
    managerOut->optionalDeviceExtensionSupport = optionalDeviceExtensionsPresent;
    managerOut->optionalDeviceExtensionFunctionList = extensionFunctions;
    managerOut->optionalDeviceExtensionCount = sizeof(optionalDeviceExtensions) / sizeof(optionalDeviceExtensions[0]);





    managerOut->pushRequiredInstanceExtension = __dbc_vkextPushRequiredInstanceExtension;

    managerOut->enumerateLayers = __dbc_vkextEnumerateLayers;
    managerOut->enumerateInstanceExtensions = __dbc_vkextEnumerateInstanceExtensions;
    managerOut->enumerateDeviceExtensions = __dbc_vkextEnumerateDeviceExtensions;

    managerOut->validateInstanceExtensions = __dbc_vkextValidateInstanceExtensions;
    managerOut->validateLayers = __dbc_vkextValidateLayers;
    managerOut->validateRequiredDeviceExtensions = __dbc_vkextValidateRequiredDeviceExtensions;
    managerOut->validateOptionalDeviceExtensions = __dbc_vkextValidateOptionalDeviceExtensions;
    managerOut->loadOptionalDeviceExtensions = __dbc_vkextLoadOptionalDeviceExtensions;

    managerOut->deinit = dbc_vkextDeinit;

    return ERR_SUCCESS;
}
