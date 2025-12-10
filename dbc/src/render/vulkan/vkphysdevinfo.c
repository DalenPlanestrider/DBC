#include "dbc/render/vulkan/vkphysdevinfo.h"
#include "dbc/render/vulkan/vklog.h"
#include "dbc/render/vulkan/vkrendertarget.h"
#include "dbc/render/vulkan/vksystem.h"

static void dbc_vkDefaultScoring(DBCVkSystem* system, DBCRenderBuilder* builder, DBCVkPhysicalDeviceInfo* info) {
    if (info->properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
        info->score += 10000;
    }

    if (info->properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU) {
        info->score += 1000;
    }

    if (info->properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU) {
        info->score -= 1000;
    }

    info->score += dbc_remapus(0, GIGABYTES(100), 0, 1000, info->memoryProperties.memoryHeaps[info->localHeapIndex].size);
    info->score += dbc_remapus(0, 128000, 0, 1000, info->properties.limits.maxImageDimension2D);
}

static ErrorCode dbc_vkFillPhysdevInfo(DBCVkSystem* system, DBCRenderBuilder* builder, VkPhysicalDevice device, DBCVkPhysicalDeviceInfo* info) {
    DBC_SCRATCH_PUSH();

    ErrorCode code = ERR_SUCCESS;
    VkResult result;

    memset(info, 0, sizeof(*info));
    info->graphicsFamily = info->presentFamily = UINT32_MAX;

    info->physicalDevice = device;

    vkGetPhysicalDeviceProperties(device, &info->properties);
    vkGetPhysicalDeviceFeatures(device, &info->features);
    vkGetPhysicalDeviceMemoryProperties(device, &info->memoryProperties);

    // Ensure the device has some local memory
    bool found = false;
    for(size_t i = 0; i < info->memoryProperties.memoryTypeCount; i++) {
        if (info->memoryProperties.memoryTypes[i].propertyFlags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) {
            info->localHeapIndex = info->memoryProperties.memoryTypes[i].heapIndex;
            found = true;
            break;
        }
    }

    if (!found) {
        VK_WARN(system, "Failed to locate any device-local memory for device {char*}", info->properties.deviceName);
        info->score = INT64_MIN;
        goto end;
    }

    VkQueueFamilyProperties* queueProps;
    uint32_t queueCount;

    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueCount, NULL);

    queueProps = dbc_alloc(dbc_scratchAllocator(), sizeof(VkQueueFamilyProperties) * queueCount);
    if (!queueProps) {
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueCount, queueProps);

    for (uint32_t i = 0; i < queueCount; i++) {
        if (info->graphicsFamily != UINT32_MAX && info->presentFamily != UINT32_MAX) {
            break;
        }

        if (queueProps[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            info->graphicsFamily = i;
        }

        bool supportsAll = true;

        for (size_t j = 0; j < system->renderTargetCount; j++) {
            DBCVkRenderTarget* rt = &system->renderTargets[j];

            if (rt->type != DBC_RENDERTARGET_TYPE_WINDOW) { continue; }

            VkBool32 presentSupport = false;
            vkGetPhysicalDeviceSurfaceSupportKHR(device, i, rt->as.windowData.surface, &presentSupport);

            if (!presentSupport) {
                supportsAll = false;
                break;
            }
        }

        if (supportsAll) {
            info->presentFamily = i;
        }
    }


    DBCVkRenderTarget* firstWindow = NULL;
    for (size_t i = 0; i < system->renderTargetCount; i++) {
        if (system->renderTargets[i].type == DBC_RENDERTARGET_TYPE_WINDOW) {
            firstWindow = &system->renderTargets[i];
            break;
        }
    }

    if (firstWindow) {
        uint32_t formatCount;
        VkSurfaceFormatKHR* formats;

        vkGetPhysicalDeviceSurfaceFormatsKHR(device, firstWindow->as.windowData.surface, &formatCount, NULL);

        formats = dbc_alloc(dbc_scratchAllocator(), sizeof(VkSurfaceFormatKHR) * formatCount);
        if (!formats) {
            code = ERR_ALLOC_FAIL;
            goto end;
        }

        vkGetPhysicalDeviceSurfaceFormatsKHR(device, firstWindow->as.windowData.surface, &formatCount, formats);

        memcpy(info->surfaceFormats, formats, MIN(sizeof(VkSurfaceFormatKHR) * formatCount, sizeof(info->surfaceFormats)));
        info->surfaceFormatCount = formatCount;

        uint32_t presentModeCount;
        VkPresentModeKHR* presentModes;

        vkGetPhysicalDeviceSurfacePresentModesKHR(device, firstWindow->as.windowData.surface, &presentModeCount, NULL);
        presentModes = dbc_alloc(dbc_scratchAllocator(), sizeof(VkPresentModeKHR) * presentModeCount);
        if (!presentModes) {
            code = ERR_ALLOC_FAIL;
            goto end;
        }

        vkGetPhysicalDeviceSurfacePresentModesKHR(device, firstWindow->as.windowData.surface, &presentModeCount, presentModes);

        memcpy(info->presentModes, presentModes, MIN(sizeof(VkPresentModeKHR) * presentModeCount, sizeof(info->presentModes)));
        info->presentModeCount = presentModeCount;

        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, firstWindow->as.windowData.surface, &info->surfaceCapabilities);
    }




    if (info->graphicsFamily == UINT32_MAX || info->presentFamily == UINT32_MAX) {
        VK_WARN(system, "Failed to find a queue family with both graphics and presentation support for all configured surfaces on device {char*}", info->properties.deviceName);
        info->score = INT64_MIN;
        goto end;
    }

    if (!dbc_strviewEmpty(builder->vulkan.deviceName)) {
        info->score = dbc_strequal(builder->vulkan.deviceName, info->properties.deviceName) ? INT64_MAX : INT64_MIN;
        goto end;
    }

    if (builder->vulkan.requireDiscrete && !(info->properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)) {
        VK_WARN(system, "Config required discrete devices, and device {char*} is not a discrete GPU", info->properties.deviceName);
        info->score = INT64_MIN;
        goto end;
    }

    if (builder->vulkan.scoringCallback) {
        builder->vulkan.scoringCallback(system, builder, info);
    }
    else {
        dbc_vkDefaultScoring(system, builder, info);
    }

end:
    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_vkEnumeratePhysicalDevices(DBCVkSystem* system, DBCRenderBuilder* builder, size_t* countOut, DBCVkPhysicalDeviceInfo* devicesOut) {
    uint32_t deviceCount = 0;
    ErrorCode code = ERR_SUCCESS;
    VkResult result;

    result = vkEnumeratePhysicalDevices(system->instance, &deviceCount, NULL);
    if (result != VK_SUCCESS) {
        code = dbc_vkErrToDBCErr(result);
        goto error;
    }

    *countOut = deviceCount;

    if (!devicesOut) {
        goto error;
    }

    DBC_SCRATCH_PUSH();
    VkPhysicalDevice* tempDevs = dbc_alloc(dbc_scratchAllocator(), sizeof(VkPhysicalDevice) * deviceCount);
    if (!tempDevs) {
        code = ERR_ALLOC_FAIL;
        goto error;
    }

    result = vkEnumeratePhysicalDevices(system->instance, &deviceCount, tempDevs);
    if (result != VK_SUCCESS) {
        code = dbc_vkErrToDBCErr(result);
        goto error;
    }

    for (size_t i = 0; i < deviceCount; i++) {
        try(dbc_vkFillPhysdevInfo(system, builder, tempDevs[i], &devicesOut[i])) {
            goto error;
        }
    }

error:
    DBC_SCRATCH_POP();
    return code;
}
