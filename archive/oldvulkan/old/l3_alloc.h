#ifndef DBC_VULKAN_ALLOC_H
#define DBC_VULKAN_ALLOC_H

#include "dbc/render/vulkan/l1_base.h"

struct VkAllocator;
typedef struct VkAllocator VkAllocator;

typedef struct VkAllocation {
    VkDeviceMemory devmem;
    VkDeviceSize offset;
    VkDeviceSize size;
    size_t chunkIndex;
} VkAllocation;

#define VK_MEM_USAGE_STATIC 1
#define VK_MEM_USAGE_DYNAMIC 2
#define VK_MEM_USAGE_UPLOAD 3

typedef struct VkAllocationCreateInfo {
    uint32_t usage;
} VkAllocationCreateInfo;

typedef struct VkAllocatedBuffer {
    VkBuffer buffer;
    VkAllocation allocation;
} VkAllocatedBuffer;

typedef struct VkAllocatedImage {
    VkImage image;
    VkAllocation allocattion;
} VkAllocatedImage;

typedef struct VkAllocatorVtable {
    ErrorCode (*init)(VkAllocator* self, DBCVulkanRenderer* vk);
    void (*deinit)(VkAllocator* self);
    VkResult (*allocBuffer)(VkAllocator* self, VkBufferCreateInfo* createInfo, VkAllocationCreateInfo* allocInfo, VkAllocatedBuffer* bufOut);
    ErrorCode (*destroyBuffer)(VkAllocator* self, VkAllocatedBuffer* buffer);
    VkResult (*allocImage)(VkAllocator* self, VkImageCreateInfo* createInfo, VkAllocationCreateInfo* allocInfo, VkAllocatedImage* imgOut);
    ErrorCode (*destroyImage)(VkAllocator* self, VkAllocatedImage* image);
} VkAllocatorVtable;

static inline bool dbc_vkValidateAllocatorVtable(VkAllocatorVtable* vtable) {
    return 
        vtable->init &&
        vtable->deinit &&
        vtable->allocBuffer &&
        vtable->destroyBuffer &&
        vtable->allocImage &&
        vtable->destroyImage;
}

typedef enum VkAllocationStrategy {
    VK_ALLOCATOR_DONT_CARE,
    VK_ALLOCATOR_ONE_ARENA,
} VkAllocationStrategy;

struct VkChunk;
typedef struct VkChunk VkChunk;

struct VkBlock;
typedef struct VkBlock VkBlock;

typedef enum VkLastAllocType {
    VK_ALLOC_UNDEFINED,
    VK_ALLOC_IMAGE,
    VK_ALLOC_BUFFER
} VkLastAllocType;

struct VkChunk {
    size_t allocationCount;
    
    VkDeviceMemory memory;
    VkDeviceSize pageCount;
    uint32_t heapIndex;
};

struct VkBlock {
    VkBlock* next;

    size_t chunkIndex;
    VkDeviceSize offset;
    VkDeviceSize size;
};

struct VkAllocator {
    DBCAllocator* allocator;
    VkAllocatorVtable vtable;
};

typedef struct VkFreelistAllocator {
    VkAllocator base;
    DBCVulkanRenderer* vk;

    VkPhysicalDeviceMemoryProperties memProps;

    size_t gpuBytes;
    size_t cpuBytes;
    size_t maxAllocations;
    VkDeviceSize granularity;
    VkDeviceSize memoryMapAlignment;
    VkDeviceSize pageSize;

    VkChunk* chunks;
    size_t chunkCount;
    size_t chunkCap;

    VkBlock* blocks;

} VkFreelistAllocator;

VkAllocator* dbc_vkAllocatorInit(DBCAllocator* allocator, VkAllocationStrategy strat);

#endif //DBC_VULKAN_ALLOC_H