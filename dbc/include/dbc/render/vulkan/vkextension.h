#ifndef DBC_VKEXTENSION_H
#define DBC_VKEXTENSION_H

#include "dbc/container/array.h"
#include "dbc/render/vulkan/vkcore.h"

struct DBCVkExtensionManager {
    DBCVkSystem* system;
    bool hasValidatedInstance;
    bool hasValidatedInstanceLayers;
    bool hasValidatedDevice;

    DBCArray requiredInstanceExtensions;
    DBCArray requiredDeviceExtensions;
    DBCArray requiredLayers;

    DBCArray optionalInstanceExtensions;
    DBCArray optionalDeviceExtensions;
    DBCArray optionalLayers;

    DBCArray enabledInstanceExtensions;
    DBCArray enabledDeviceExtensions;
    DBCArray enabledLayers;
};

ErrorCode dbc_vkExtCreate(DBCVkSystem* system, DBCVkExtensionManager** managerOut);
void dbc_vkExtDestroy(DBCVkExtensionManager* manager);

ErrorCode dbc_vkExtAddRequiredInstanceExtension(DBCVkExtensionManager* manager, const char* name);
ErrorCode dbc_vkExtAddRequiredDeviceExtension(DBCVkExtensionManager* manager, const char* name);
ErrorCode dbc_vkExtAddRequiredLayer(DBCVkExtensionManager* manager, const char* name);

ErrorCode dbc_vkExtAddOptionalInstanceExtension(DBCVkExtensionManager* manager, const char* name);
ErrorCode dbc_vkExtAddOptionalDeviceExtension(DBCVkExtensionManager* manager, const char* name);
ErrorCode dbc_vkExtAddOptionalLayer(DBCVkExtensionManager* manager, const char* name);

bool dbc_vkExtIsInstanceExtensionSupported(DBCVkExtensionManager* manager, const char* name);
bool dbc_vkExtIsDeviceExtensionSupported(DBCVkExtensionManager* manager, const char* name);
bool dbc_vkExtIsLayerSupported(DBCVkExtensionManager* manager, const char* name);

ErrorCode dbc_vkExtValidateAndCreateInstanceExtensionList(DBCVkExtensionManager* manager, size_t* countOut, const char** listOut);
ErrorCode dbc_vkExtValidateAndCreateDeviceExtensionList(DBCVkExtensionManager* manager, DBCVkPhysicalDeviceInfo* deviceInfo, size_t* countOut, const char** listOut);
ErrorCode dbc_vkExtValidateAndCreateLayerList(DBCVkExtensionManager* manager, size_t* countOut, const char** listOut);

#endif //DBC_VKEXTENSION_H
