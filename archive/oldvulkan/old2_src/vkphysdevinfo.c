#include "dbc/render/vulkan/vkphysdevinfo.h"
#include "dbc/render/vulkan/vkrenderer.h"

/*
bool __dbc_vkDeviceExtensionsSupported(VkPhysicalDeviceInfo* info) {
}
*/

ErrorCode dbc_vkPhysicalDeviceInfoInit(VkRenderer* renderer, DBCOptWindow* window, VkPhysicalDevice device, VkPhysicalDeviceInfo* info) {

    VkWindowData* windata = renderer->windowManager.windowData(&renderer->windowManager, window);
    if (!windata) { return ERR_INVALID_STATE; }

    info->dev = device;

    vkGetPhysicalDeviceProperties(info->dev, &info->properties);
    vkGetPhysicalDeviceFeatures(info->dev, &info->features);

    uint32_t queueFamCount;
    vkGetPhysicalDeviceQueueFamilyProperties(info->dev, &queueFamCount, NULL);

    VkQueueFamilyProperties* queues = dbc_alloc(dbc_scratchAllocator(), queueFamCount * sizeof(VkQueueFamilyProperties));
    vkGetPhysicalDeviceQueueFamilyProperties(info->dev, &queueFamCount, queues);

    for(size_t i = 0; i < queueFamCount; i++) {
        if (info->graphicsFamilyPresent && info->presentFamilyPresent) { break; }

        if (queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            info->graphicsFamily = i;
            info->graphicsFamilyPresent = true;
        }


        VkBool32 presentSupport = false;
        vkGetPhysicalDeviceSurfaceSupportKHR(info->dev, i, windata->windowState.surface, &presentSupport);

        if (presentSupport) {
            info->presentFamily = i;
            info->presentFamilyPresent = true;
        }
    }

    if (!info->graphicsFamilyPresent || renderer->extensions.validateRequiredDeviceExtensions(&renderer->extensions, info) != ERR_SUCCESS) {
        info->score = 0;
        return ERR_SUCCESS;
    }

    if (info->properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
        info->score += 1000;
    }

    info->score += info->properties.limits.maxImageDimension2D;

    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(info->dev, windata->windowState.surface, &info->surfaceCapabilities);

    uint32_t formatCount;
    vkGetPhysicalDeviceSurfaceFormatsKHR(info->dev, windata->windowState.surface, &formatCount, NULL);

    VkSurfaceFormatKHR* formats = dbc_alloc(dbc_scratchAllocator(), formatCount * sizeof(VkSurfaceFormatKHR));
    if (!formats) { return ERR_ALLOC_FAIL; }

    vkGetPhysicalDeviceSurfaceFormatsKHR(info->dev, windata->windowState.surface, &formatCount, formats);

    bool formatFound = false;
    for(size_t i = 0; i < formatCount; i++) {
        if (formats[i].format == VK_FORMAT_B8G8R8A8_SRGB && formats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            info->bestSurfaceFormat = formats[i];
            formatFound = true;
            break;
        }
    }

    if (!formatFound) {
        info->bestSurfaceFormat = formats[0];
    }

    uint32_t presentModeCount;
    vkGetPhysicalDeviceSurfacePresentModesKHR(info->dev, windata->windowState.surface, &presentModeCount, NULL);

    VkPresentModeKHR* presentModes = dbc_alloc(dbc_scratchAllocator(), presentModeCount * sizeof(VkPresentModeKHR));
    if (!presentModes) { return ERR_ALLOC_FAIL; }

    vkGetPhysicalDeviceSurfacePresentModesKHR(info->dev, windata->windowState.surface, &presentModeCount, presentModes);

    bool modeFound = false;
    for(size_t i = 0; i < presentModeCount; i++) {
        if (presentModes[i] == VK_PRESENT_MODE_MAILBOX_KHR) {
            info->bestSurfacePresentMode = VK_PRESENT_MODE_MAILBOX_KHR;
            modeFound = true;
            break;
        }
    }

    if (!modeFound) {
        info->bestSurfacePresentMode = VK_PRESENT_MODE_FIFO_KHR;
    }

    return ERR_SUCCESS;
}
