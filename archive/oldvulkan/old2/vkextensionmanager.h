#ifndef DBC_VKEXTENSIONMANAGER_H
#define DBC_VKEXTENSIONMANAGER_H

#include "dbc/core/core.h"
#include "dbc/render/vulkan/volk.h"

struct VkExtensionManager;
typedef struct VkExtensionManager VkExtensionManager;

struct VkRenderer;
typedef struct VkRenderer VkRenderer;

struct VkPhysicalDeviceInfo;
typedef struct VkPhysicalDeviceInfo VkPhysicalDeviceInfo;

extern bool optionalDeviceExtensionsPresent[];

#define VK_OPT_EXT_DYNAMIC_RENDER_SUPPORTED optionalDeviceExtensionsPresent[0]

typedef struct {
    PFN_vkVoidFunction* func;
    const char* name;
} VkExtensionFunction;

typedef struct {
    size_t count;
    VkExtensionFunction* functions;
} VkExtensionFunctionList;

struct VkExtensionManager {
    VkRenderer* parent;

    const char** requiredInstanceExtensions;
    size_t requiredInstanceExtensionCount;

    const char** requiredDeviceExtensions;
    size_t requiredDeviceExtensionCount;

    const char** requiredLayers;
    size_t requiredLayerCount;

    const char** optionalDeviceExtensions;
    bool* optionalDeviceExtensionSupport;
    VkExtensionFunctionList* optionalDeviceExtensionFunctionList;
    size_t optionalDeviceExtensionCount;

    ErrorCode (*pushRequiredInstanceExtension)(VkExtensionManager* self, const char* name);

    ErrorCode (*enumerateLayers)(VkExtensionManager* self, uint32_t* count, const char** nullable layerOut);
    ErrorCode (*enumerateInstanceExtensions)(VkExtensionManager* self, uint32_t* count, const char** nullable extOut);
    ErrorCode (*enumerateDeviceExtensions)(VkExtensionManager* self, uint32_t* count, const char** nullable extOut);

    ErrorCode (*validateInstanceExtensions)(VkExtensionManager* self);
    ErrorCode (*validateLayers)(VkExtensionManager* self);
    ErrorCode (*validateRequiredDeviceExtensions)(VkExtensionManager* self, VkPhysicalDeviceInfo* info);
    ErrorCode (*validateOptionalDeviceExtensions)(VkExtensionManager* self, VkPhysicalDeviceInfo* info);

    ErrorCode (*loadOptionalDeviceExtensions)(VkExtensionManager* self);


    void (*deinit)(VkExtensionManager* self);
};

ErrorCode dbc_vkExtensionManagerInit(VkRenderer* renderer, VkExtensionManager* managerOut);

#endif //DBC_VKEXTENSIONMANAGER_H
