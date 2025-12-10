#ifndef DBC_VKALLOCATOR_H
#define DBC_VKALLOCATOR_H

#include "dbc/core/core.h"
#include "dbc/render/vulkan/volk.h"

struct VkRenderer;
typedef struct VkRenderer VkRenderer;

struct VkAllocator;
typedef struct VkAllocator VkAllocator;

struct VkAllocation;
typedef struct VkAllocation VkAllocation;

struct VkAllocBuffer;
typedef struct VkAllocBuffer VkAllocBuffer;

struct VkAllocImage;
typedef struct VkAllocImage VkAllocImage;

struct VkAllocCreateInfo;
typedef struct VkAllocCreateInfo VkAllocCreateInfo;

struct VkAllocation { // Is binary compatible with VmaAllocationInfo, +8 bytes at the end for the allocation
    uint32_t memoryType;
    VkDeviceMemory deviceMemory;
    VkDeviceSize offset;
    VkDeviceSize size;
    uint8_t padding[sizeof(void*) * 4];
};

struct VkAllocBuffer {
    VkBuffer buffer;
    VkAllocation allocation;
};

struct VkAllocImage {
    VkImage image;
    VkAllocation allocation;
};

typedef enum {
    VK_MEMORY_LOCATION_HOST,
    VK_MEMORY_LOCATION_DEVICE
} VkMemoryLocation;

struct VkAllocCreateInfo {
    VkMemoryLocation location;

    union {
        VkBufferCreateInfo buffer;
        VkImageCreateInfo image;
    };
};

struct VkAllocator {
    ErrorCode (*allocBuffer)(VkAllocator* self, VkAllocCreateInfo* info, VkAllocBuffer* bufferOut);
    ErrorCode (*allocImage)(VkAllocator* self, VkAllocCreateInfo* info, VkAllocImage* imageOut);
    ErrorCode (*reallocBuffer)(VkAllocator* self, VkAllocCreateInfo* info, VkAllocBuffer* currentBuffer);
    void (*freeBuffer)(VkAllocator* self, VkAllocBuffer* buffer);
    void (*freeImage)(VkAllocator* self, VkAllocImage* image);
    void (*deinit)(VkAllocator* self);
};

ErrorCode dbc_vkFreelistAllocatorInit(VkRenderer* renderer, VkAllocator** allocatorOut);
ErrorCode dbc_vkVMAAllocatorInit(VkRenderer* renderer, VkAllocator** allocatorOut);

#endif //DBC_VKALLOCATOR_H
