#include "dbc/render/vulkan/vkextension.h"
#include "dbc/render/vulkan/vklog.h"
#include "dbc/render/vulkan/vksystem.h"

ErrorCode dbc_vkExtCreate(DBCVkSystem* system, DBCVkExtensionManager** managerOut) {
    DBCVkExtensionManager* manager = dbc_alloc(system->base.allocator, sizeof(DBCVkExtensionManager));
    if (!manager) {
        return ERR_ALLOC_FAIL;
    }

    memset(manager, 0, sizeof(*manager));

    manager->system = system;

    manager->requiredInstanceExtensions = dbc_arrayInit(str*, system->base.allocator);
    manager->requiredDeviceExtensions = dbc_arrayInit(str*, system->base.allocator);
    manager->requiredLayers = dbc_arrayInit(str*, system->base.allocator);

    manager->optionalInstanceExtensions = dbc_arrayInit(str*, system->base.allocator);
    manager->optionalDeviceExtensions = dbc_arrayInit(str*, system->base.allocator);
    manager->optionalLayers = dbc_arrayInit(str*, system->base.allocator);

    manager->enabledInstanceExtensions = dbc_arrayInit(str*, system->base.allocator);
    manager->enabledDeviceExtensions = dbc_arrayInit(str*, system->base.allocator);
    manager->enabledLayers = dbc_arrayInit(str*, system->base.allocator);

    *managerOut = manager;
    return ERR_SUCCESS;
}


void destroyArray(DBCArray* arr) { foreach(str**, extPtr, arr) { dbc_free((*extPtr)->allocator, *extPtr); } dbc_arrayDeinit(arr); }
void dbc_vkExtDestroy(DBCVkExtensionManager* manager) {
    if (!manager) { return; }

    destroyArray(&manager->requiredInstanceExtensions);
    destroyArray(&manager->requiredDeviceExtensions);
    destroyArray(&manager->requiredLayers);

    destroyArray(&manager->optionalInstanceExtensions);
    destroyArray(&manager->optionalDeviceExtensions);
    destroyArray(&manager->optionalLayers);

    destroyArray(&manager->enabledInstanceExtensions);
    destroyArray(&manager->enabledDeviceExtensions);
    destroyArray(&manager->enabledLayers);

    dbc_free(manager->system->base.allocator, manager);
}

#undef destroy_array

ErrorCode dbc_vkExtAddRequiredInstanceExtension(DBCVkExtensionManager* manager, const char* name) {
    foreach(str**, extPtr, &manager->requiredInstanceExtensions) {
        if (dbc_strequal(*extPtr, name)) {
            return ERR_SUCCESS;
        }
    }

    str* ext = dbc_strdup(manager->system->base.allocator, name);
    if (!ext) { return ERR_ALLOC_FAIL; }

    return dbc_arrayPush(&manager->requiredInstanceExtensions, &ext);
}

ErrorCode dbc_vkExtAddRequiredDeviceExtension(DBCVkExtensionManager* manager, const char* name) {
    foreach(str**, extPtr, &manager->requiredDeviceExtensions) {
        if (dbc_strequal(*extPtr, name)) {
            return ERR_SUCCESS;
        }
    }

    str* ext = dbc_strdup(manager->system->base.allocator, name);
    if (!ext) { return ERR_ALLOC_FAIL; }

    return dbc_arrayPush(&manager->requiredDeviceExtensions, &ext);
}

ErrorCode dbc_vkExtAddRequiredLayer(DBCVkExtensionManager* manager, const char* name) {
    foreach(str**, extPtr, &manager->requiredLayers) {
        if (dbc_strequal(*extPtr, name)) {
            return ERR_SUCCESS;
        }
    }

    str* ext = dbc_strdup(manager->system->base.allocator, name);
    if (!ext) { return ERR_ALLOC_FAIL; }

    return dbc_arrayPush(&manager->requiredLayers, &ext);
}

ErrorCode dbc_vkExtAddOptionalInstanceExtension(DBCVkExtensionManager* manager, const char* name) {
    foreach(str**, extPtr, &manager->optionalInstanceExtensions) {
        if (dbc_strequal(*extPtr, name)) {
            return ERR_SUCCESS;
        }
    }

    str* ext = dbc_strdup(manager->system->base.allocator, name);
    if (!ext) { return ERR_ALLOC_FAIL; }

    return dbc_arrayPush(&manager->optionalInstanceExtensions, &ext);
}

ErrorCode dbc_vkExtAddOptionalDeviceExtension(DBCVkExtensionManager* manager, const char* name) {
    foreach(str**, extPtr, &manager->optionalDeviceExtensions) {
        if (dbc_strequal(*extPtr, name)) {
            return ERR_SUCCESS;
        }
    }

    str* ext = dbc_strdup(manager->system->base.allocator, name);
    if (!ext) { return ERR_ALLOC_FAIL; }

    return dbc_arrayPush(&manager->optionalDeviceExtensions, &ext);
}


ErrorCode dbc_vkExtAddOptionalLayer(DBCVkExtensionManager* manager, const char* name) {
    foreach(str**, extPtr, &manager->optionalLayers) {
        if (dbc_strequal(*extPtr, name)) {
            return ERR_SUCCESS;
        }
    }

    str* ext = dbc_strdup(manager->system->base.allocator, name);
    if (!ext) { return ERR_ALLOC_FAIL; }

    return dbc_arrayPush(&manager->optionalLayers, &ext);
}

bool dbc_vkExtIsInstanceExtensionSupported(DBCVkExtensionManager* manager, const char* name) {
    foreach(str**, extPtr, &manager->enabledInstanceExtensions) {
        if (dbc_strequal(*extPtr, name)) { return true; }
    }

    return false;
}

bool dbc_vkExtIsDeviceExtensionSupported(DBCVkExtensionManager* manager, const char* name) {
    foreach(str**, extPtr, &manager->enabledDeviceExtensions) {
        strview view = dbc_strviewFrom(*extPtr);
        if (dbc_strequal(*extPtr, name)) { return true; }
    }

    return false;
}

bool dbc_vkExtIsLayerSupported(DBCVkExtensionManager* manager, const char* name) {
    foreach(str**, extPtr, &manager->enabledLayers) {
        if (dbc_strequal(*extPtr, name)) { return true; }
    }

    return false;
}

ErrorCode dbc_vkExtValidateAndCreateInstanceExtensionList(DBCVkExtensionManager* manager, size_t* countOut, const char** listOut) {
    DBC_ASSERT(manager->system->initState >= DBCVK_INIT_EXTENSIONS, "Too early to validate extensions!");

    if (!manager->hasValidatedInstance) {
        DBC_SCRATCH_PUSH();

        ErrorCode code = ERR_SUCCESS;

        uint32_t extCount;
        VkResult result = vkEnumerateInstanceExtensionProperties(NULL, &extCount, NULL);

        if (result != VK_SUCCESS) { code = dbc_vkErrToDBCErr(result); goto validateerror; }

        VkExtensionProperties* props = dbc_alloc(dbc_scratchAllocator(), extCount * sizeof(VkExtensionProperties));

        result = vkEnumerateInstanceExtensionProperties(NULL, &extCount, props);
        if (result != VK_SUCCESS) { code = dbc_vkErrToDBCErr(code); goto validateerror; }

        foreach(str**, extPtr, &manager->requiredInstanceExtensions) {
            str* ext = *extPtr;

            bool found = false;
            for (size_t i = 0; i < extCount; i++) {
                if (dbc_strequal(ext, props[i].extensionName)) {
                    found = true;
                    break;
                }
            }

            if (!found) {
                VK_ERROR(manager->system, "Missing required instance extension: {str*}", ext);
                VK_ERROR(manager->system, "Known extensions: ");

                for (size_t i = 0; i < extCount; i++) {
                    VK_ERROR(manager->system, "{char*}", props[i].extensionName);
                }

                code = ERR_MISSING_VULKAN_EXTENSION;
                goto validateerror;
            }

            str* cpy = dbc_strdup(ext->allocator, ext);
            try(dbc_arrayPush(&manager->enabledInstanceExtensions, &cpy)) { goto validateerror; }
        }

        foreach(str**, optExtPtr, &manager->optionalInstanceExtensions) {
            str* ext = *optExtPtr;

            bool found = false;
            for (size_t i = 0; i < extCount; i++) {
                if (dbc_strequal(ext, props[i].extensionName)) {
                    found = true;
                    break;
                }
            }

            if (!found) {
                VK_VERBOSE(manager->system, "Optional instance extension not found: {str*}", ext);
                continue;
            }

            str* cpy = dbc_strdup(ext->allocator, ext);
            try(dbc_arrayPush(&manager->enabledInstanceExtensions, &cpy)) { goto validateerror; }
        }

validateerror:
        DBC_SCRATCH_POP();
        if (code) {
            return code;
        }
        else {
            manager->hasValidatedInstance = true;
        }
    }

    *countOut = manager->enabledInstanceExtensions.size;

    if (listOut) {
        for (size_t i = 0; i < manager->enabledInstanceExtensions.size; i++) {
            str** extPtr = dbc_arrayAt(&manager->enabledInstanceExtensions, i);
            listOut[i] = (*extPtr)->data;
        }
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_vkExtValidateAndCreateDeviceExtensionList(DBCVkExtensionManager* manager, DBCVkPhysicalDeviceInfo* deviceInfo, size_t* countOut, const char** listOut) {
    if (!manager->hasValidatedDevice) {
        ErrorCode code = ERR_SUCCESS;
        VkResult result;
        DBC_SCRATCH_PUSH();

        uint32_t extCount = 0;
        VkExtensionProperties* props = NULL;

        result = vkEnumerateDeviceExtensionProperties(deviceInfo->physicalDevice, NULL, &extCount, NULL);
        if (result != VK_SUCCESS) { code = dbc_vkErrToDBCErr(result); goto validateerror; }

        if (extCount > 0) {
            props = dbc_alloc(dbc_scratchAllocator(), extCount * sizeof(VkExtensionProperties));
            if (!props) { code = ERR_ALLOC_FAIL; goto validateerror; }

            result = vkEnumerateDeviceExtensionProperties(deviceInfo->physicalDevice, NULL, &extCount, props);
            if (result != VK_SUCCESS) { code = dbc_vkErrToDBCErr(result); goto validateerror; }

            foreach(str**, extPtr, &manager->requiredDeviceExtensions) {
                str* ext = *extPtr;

                bool found = false;
                for (size_t i = 0; i < extCount; i++) {
                    if (dbc_strequal(ext, props[i].extensionName)) {
                        found = true;
                        break;
                    }
                }

                if (!found) {
                    VK_ERROR(manager->system, "Missing required device extension: {str*}", ext);
                    VK_ERROR(manager->system, "Known extensions: ");

                    for (size_t i = 0; i < extCount; i++) {
                        VK_ERROR(manager->system, "{char*}", props[i].extensionName);
                    }

                    code = ERR_MISSING_VULKAN_EXTENSION;
                    goto validateerror;
                }

                str* cpy = dbc_strdup(ext->allocator, ext);
                try(dbc_arrayPush(&manager->enabledDeviceExtensions, &cpy)) { goto validateerror; }
            }
        }

        foreach(str**, optExtPtr, &manager->optionalDeviceExtensions) {
            str* ext = *optExtPtr;

            bool found = false;
            for (size_t i = 0; i < extCount; i++) {
                if (dbc_strequal(ext, props[i].extensionName)) {
                    found = true;
                    break;
                }
            }

            if (!found) {
                VK_VERBOSE(manager->system, "Optional device extension not found: {str*}", ext);
                continue;
            }

            str* cpy = dbc_strdup(ext->allocator, ext);
            try(dbc_arrayPush(&manager->enabledDeviceExtensions, &cpy)) { goto validateerror; }
        }

validateerror:
        DBC_SCRATCH_POP();
        if (code) {
            return code;
        }
        else {
            manager->hasValidatedDevice = true;
        }
    }

    *countOut = manager->enabledDeviceExtensions.size;

    if (listOut) {
        for (size_t i = 0; i < manager->enabledDeviceExtensions.size; i++) {
            str** extPtr = dbc_arrayAt(&manager->enabledDeviceExtensions, i);
            listOut[i] = (*extPtr)->data;
        }
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_vkExtValidateAndCreateLayerList(DBCVkExtensionManager* manager, size_t* countOut, const char** listOut) {
    DBC_ASSERT(manager->system->initState >= DBCVK_INIT_EXTENSIONS, "Too early to validate extensions!");

    if (!manager->hasValidatedInstanceLayers) {
        DBC_SCRATCH_PUSH();

        ErrorCode code = ERR_SUCCESS;
        uint32_t layerCount;
        VkResult result = vkEnumerateInstanceLayerProperties(&layerCount, NULL);

        if (result != VK_SUCCESS) { code = dbc_vkErrToDBCErr(result); goto validateerror; }

        VkLayerProperties* props = dbc_alloc(dbc_scratchAllocator(), layerCount * sizeof(VkLayerProperties));
        result = vkEnumerateInstanceLayerProperties(&layerCount, props);

        if (result != VK_SUCCESS) { code = dbc_vkErrToDBCErr(result); goto validateerror; }

        foreach(str**, layerPtr, &manager->requiredLayers) {
            str* layer = *layerPtr;

            bool found = false;
            for (size_t i = 0; i < layerCount; i++) {
                if (dbc_strequal(layer, props[i].layerName)) {
                    found = true;
                    break;
                }
            }

            if (!found) {
                VK_ERROR(manager->system, "Missing required instance layer: {str*}", layer);
                VK_ERROR(manager->system, "Known layers: ");
                for (size_t i = 0; i < layerCount; i++) {
                    VK_ERROR(manager->system, "{char*}", props[i].layerName);
                }
            }

            str* cpy = dbc_strdup(layer->allocator, layer);
            try(dbc_arrayPush(&manager->enabledLayers, &cpy)) { goto validateerror; }
        }

validateerror:
        DBC_SCRATCH_POP();
        if (code) {
            return code;
        }
        else {
            manager->hasValidatedInstanceLayers = true;
        }
    }

    *countOut = manager->enabledLayers.size;

    if (listOut) {
        for (size_t i = 0; i < manager->enabledLayers.size; i++) {
            str** layerPtr = dbc_arrayAt(&manager->enabledLayers, i);
            listOut[i] = (*layerPtr)->data;
        }
    }

    return ERR_SUCCESS;
}
