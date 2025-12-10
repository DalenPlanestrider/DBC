#ifndef DBC_VKRESOURCE_H
#define DBC_VKRESOURCE_H

#include "dbc/render/render.h"
#include "dbc/render/vulkan/vkcore.h"

typedef struct DBCVkAllocation {
    // Binary layout matches VmaAllocationInfo up to 'size' field,
    // with additional 32 bytes to store the VmaAllocation opaquely
    uint32_t memoryType;
    VkDeviceMemory deviceMemory;
    VkDeviceSize offset;
    VkDeviceSize size;
    uint8_t padding[sizeof(void*) * 4];
} DBCVkAllocation;

struct DBCVkImage {
    DBCResource handle;
    uint32_t refct;
    VkImage image;
    DBCVkAllocation allocation;
};

struct DBCVkImageView {
    DBCResource handle;
    uint32_t refct;
    DBCResource image;
    VkImageView view;
};

struct DBCVkBuffer {
    DBCResource handle;
    uint32_t refct;
    VkBuffer buffer;
    DBCVkAllocation allocation;
};

struct DBCVkSwapchain {
    DBCResource handle;
    uint32_t refct;
    VkSwapchainKHR swapchain;
};

enum DBCVkMemoryLocation {
    DBCVK_MEMORY_LOCATION_DEVICE,
    DBCVK_MEMORY_LOCATION_HOST
};


typedef struct DBCVkBufferAllocationInfo {
    VkMemoryPropertyFlags requiredFlags;
    DBCVkMemoryLocation memoryLocation;
    VkBufferUsageFlags bufferUsage;
    VkDeviceSize bufferSize;
} DBCVkBufferAllocationInfo;

typedef struct DBCVkImageAllocationInfo {
    VkMemoryPropertyFlags requiredFlags;
    DBCVkMemoryLocation memoryLocation;
    VkImageUsageFlags imageUsage;
    VkExtent3D imageDimensions;
    size_t imageChannels;
} DBCVkImageAllocationInfo;

typedef struct DBCVkResourceCreateInfo {
    uint8_t type;

    union {
        VkSwapchainCreateInfoKHR swapchain;
        DBCVkBufferAllocationInfo buffer;
        DBCVkImageAllocationInfo image;

        struct {
            DBCResource image;
            VkImageViewCreateInfo createInfo;
        } imageview;

        const DBCCmdShaderCreate* shader;
    } data;
} DBCVkResourceCreateInfo;

#endif //DBC_VKRESOURCE_H
