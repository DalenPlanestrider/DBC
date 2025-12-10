#ifndef DBC_VKPHYSDEVINFO_H
#define DBC_VKPHYSDEVINFO_H

#include "dbc/render/vulkan/volk.h"
#include "dbc/core/allocator.h"
#include "dbc/window/window.h"

struct VkRenderer;
typedef struct VkRenderer VkRenderer;

struct VkPhysicalDeviceInfo;
typedef struct VkPhysicalDeviceInfo VkPhysicalDeviceInfo;


/** A physical device, and a collection of associated info. No dynamic allocation. */
typedef struct VkPhysicalDeviceInfo {
    VkPhysicalDevice dev;
    uint32_t score;
    VkPhysicalDeviceFeatures features;
    VkPhysicalDeviceProperties properties;
    uint32_t graphicsFamily;
    uint32_t presentFamily;
    bool graphicsFamilyPresent;
    bool presentFamilyPresent;
    VkSurfaceCapabilitiesKHR surfaceCapabilities;
    VkSurfaceFormatKHR bestSurfaceFormat;
    VkPresentModeKHR bestSurfacePresentMode;
} VkPhysicalDeviceInfo;

ErrorCode dbc_vkPhysicalDeviceInfoInit(VkRenderer* renderer, DBCOptWindow* window, VkPhysicalDevice physicalDevice, VkPhysicalDeviceInfo* infoOut);

#endif //DBC_VKPHYSDEVINFO_H
