#ifndef DBC_VKPHYSDEVINFO_H
#define DBC_VKPHYSDEVINFO_H

#include "dbc/render/vulkan/vkcore.h"
#include "dbc/render/render.h"

#define DBCVK_PHYSDEV_MAX_MODES_FORMATS 64

struct DBCVkPhysicalDeviceInfo {
    VkPhysicalDevice physicalDevice;
    uint32_t graphicsFamily, presentFamily;

    VkPhysicalDeviceProperties properties;
    VkPhysicalDeviceMemoryProperties memoryProperties;
    uint32_t localHeapIndex;

    VkPhysicalDeviceFeatures features;
    VkSurfaceCapabilitiesKHR surfaceCapabilities;

    int64_t score;
    uint32_t deviceID;

    uint32_t surfaceFormatCount, presentModeCount;
    VkSurfaceFormatKHR surfaceFormats[DBCVK_PHYSDEV_MAX_MODES_FORMATS];
    VkPresentModeKHR presentModes[DBCVK_PHYSDEV_MAX_MODES_FORMATS];
};

ErrorCode dbc_vkEnumeratePhysicalDevices(DBCVkSystem* system, DBCRenderBuilder* builder, size_t* countOut, DBCVkPhysicalDeviceInfo* devicesOut);

#endif //DBC_VKPHYSDEVINFO_H
