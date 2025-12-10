#include "dbc/render/vulkan/l3_alloc.h"

#ifndef DBC_VK_MIN_PAGE_SIZE
    #define DBC_VK_MIN_PAGE_SIZE KILOBYTES(4)
#endif

#include "math.h"

static bool __dbc_isPowTwo(uint64_t x) {
    return x != 0 && ((x & (x - 1)) == 0);
}



static ErrorCode __dbc_vkFreelistInit(VkAllocator* s, DBCVulkanRenderer* vk) {
    VkFreelistAllocator* self = (VkFreelistAllocator*)s;

    self->vk = vk;
    vkGetPhysicalDeviceMemoryProperties(vk->physDev, &self->memProps);

    for(size_t i = 0; i < MIN(2, self->memProps.memoryHeapCount); i++) {
        if (self->memProps.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) {
            // GPU VRAM
            self->gpuBytes = self->memProps.memoryHeaps[i].size;
        }
        else {
            // RAM
            self->cpuBytes = self->memProps.memoryHeaps[i].size;
        }
    }

    VK_TRACE("VRAM available: {bytes} (gpu), {bytes} (host)", self->gpuBytes, self->cpuBytes);

    VkPhysicalDeviceMaintenance3Properties physDevMaintProps = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_3_PROPERTIES
    };

    VkPhysicalDeviceProperties2 devProps = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
        .pNext = &physDevMaintProps
    };

    vkGetPhysicalDeviceProperties2(vk->physDev, &devProps);

    VkDeviceSize maxAllocSize = physDevMaintProps.maxMemoryAllocationSize;


    self->maxAllocations = devProps.properties.limits.maxMemoryAllocationCount;
    self->granularity = devProps.properties.limits.bufferImageGranularity;

    self->pageSize = self->granularity;

    while(self->gpuBytes / self->maxAllocations > self->pageSize) {
        self->pageSize *= 2;
    }

    self->memoryMapAlignment = devProps.properties.limits.minMemoryMapAlignment;

    DBC_ASSERT(__dbc_isPowTwo(self->memoryMapAlignment), "GPU has an alignment that is not a power of two");

    self->pageSize = MAX(self->pageSize, DBC_VK_MIN_PAGE_SIZE);

    if (self->gpuBytes / self->maxAllocations > maxAllocSize) {
        VK_WARN("The driver's max allocation count and max alloc size means it's impossible to allocate the whole gpu memory???");
    }

    self->pageSize = MIN(self->pageSize, maxAllocSize);

    VK_TRACE("GPU memory properties:\n\tCalculated Page Size: {bytes}\n\tMap Alignment: {bytes}\n\tBuffer-Image Granularity: {bytes}\n\tMax Allocations: {uint64_t}\n\tMax Allocation Size: {bytes}",
        self->pageSize,
        self->memoryMapAlignment,
        self->granularity,
        self->maxAllocations,
        maxAllocSize
    );

    return ERR_SUCCESS;
}

static void __dbc_vkFreelistDeinit(VkAllocator* s) {
    VkFreelistAllocator* self = (VkFreelistAllocator*)s;

    VkBlock* cur = self->blocks;
    VkBlock* next = NULL;

    while(cur) {
        next = cur->next;
        dbc_free(s->allocator, cur);
        cur = next;
    }

    for(size_t i = 0; i < self->chunkCount; i++) {
        if (self->chunks[i].allocationCount != 0) {
            VK_ERROR("Vulkan object not destroyed before allocator");
        }

        vkFreeMemory(self->vk->device, self->chunks[i].memory, self->vk->vkCPUAlloc);
    }

    dbc_free(self->base.allocator, self->chunks);

    memset(self, 0, sizeof(*self));
}

static uint32_t __dbc_vkFindTypeWithProperties(VkFreelistAllocator* self, uint32_t typeFilter, VkMemoryPropertyFlags properties) {
    for(uint32_t i = 0; i < self->memProps.memoryTypeCount; i++) {
        if (typeFilter & (1 << i) && (self->memProps.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }

    return UINT32_MAX;
}

static VkResult __dbc_vkFreelistNewChunk(VkFreelistAllocator* self, uint32_t memTypeIndex, VkDeviceSize size) {
    size_t pageCount = MAX(1, size / self->pageSize);
    if (size > self->pageSize && size % self->pageSize != 0) {
        pageCount++;
    }

    if (self->chunkCap == 0) {
        size_t chunkCap = 10;
        VkChunk* newChunks = dbc_alloc(self->base.allocator, chunkCap * sizeof(VkChunk));
        if (!newChunks) { return VK_ERROR_OUT_OF_POOL_MEMORY; }
        
        self->chunkCap = chunkCap;
        self->chunks = newChunks;
    } 
    else if (self->chunkCount >= self->chunkCap - 1) {
        size_t newSize = self->chunkCap * 2;
        VkChunk* newChunks = dbc_realloc(self->base.allocator, self->chunks, newSize * sizeof(VkChunk));
        if (!newChunks) { return VK_ERROR_OUT_OF_POOL_MEMORY; }

        self->chunkCap = newSize;
        self->chunks = newChunks;
    }

    VkMemoryAllocateInfo allocInfo = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = pageCount * self->pageSize,
        .memoryTypeIndex = memTypeIndex
    };

    VkDeviceMemory memory;
    VkResult result;

    if ((result = vkAllocateMemory(self->vk->device, &allocInfo, self->vk->vkCPUAlloc, &memory))) {
        return result;
    }

    size_t chunkId = self->chunkCount;
    self->chunkCount++;
    
    self->chunks[chunkId] = (VkChunk){
        .memory = memory,
        .pageCount = pageCount,
        .heapIndex = self->memProps.memoryTypes[memTypeIndex].heapIndex
    };

    VkBlock* newBlock = dbc_alloc(self->base.allocator, sizeof(VkBlock));
    if (!newBlock) {
        vkFreeMemory(self->vk->device, memory, self->vk->vkCPUAlloc);
        return VK_ERROR_OUT_OF_POOL_MEMORY;
    }

    *newBlock = (VkBlock){
        .next = self->blocks,
        .chunkIndex = chunkId,
        .offset = 0,
        .size = allocInfo.allocationSize
    };

    self->blocks = newBlock;

    return VK_SUCCESS;
}

static VkResult __dbc_vkFreelistBufferAlloc(VkAllocator* s, VkBufferCreateInfo* bufInfo, VkAllocationCreateInfo* allocInfo, VkAllocatedBuffer* bufOut) {
    VkFreelistAllocator* self = (VkFreelistAllocator*)s;

    VkResult result;

    if (allocInfo->usage == VK_MEM_USAGE_UPLOAD) {
        bufInfo->usage |= VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    }
    else if (allocInfo->usage == VK_MEM_USAGE_STATIC) {
        bufInfo->usage |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    }

    VkBuffer buffer;
    if ((result = vkCreateBuffer(self->vk->device, bufInfo, self->vk->vkCPUAlloc, &buffer)) != VK_SUCCESS) {
        return result;
    }

    VkMemoryRequirements memReq = {0};
    vkGetBufferMemoryRequirements(self->vk->device, buffer, &memReq);

    VkDeviceSize realSize = dbc_alignForward((uintptr_t)(memReq.size + self->granularity), (size_t)memReq.alignment);

    uint32_t memProperties = 0;

    if (allocInfo->usage == VK_MEM_USAGE_STATIC) {
        memProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    }
    else if (allocInfo->usage == VK_MEM_USAGE_DYNAMIC || allocInfo->usage == VK_MEM_USAGE_UPLOAD) {
        memProperties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    }
    else {
        vkDestroyBuffer(self->vk->device, buffer, self->vk->vkCPUAlloc);
        return VK_ERROR_FORMAT_NOT_SUPPORTED; // Not exactly correct here, but the best for "hey, wrong params"
    }

    uint32_t typeIndex = __dbc_vkFindTypeWithProperties(self, memReq.memoryTypeBits, memProperties);

    if (typeIndex == UINT32_MAX) {
        VK_ERROR("No suitable type for allocation");
        vkDestroyBuffer(self->vk->device, buffer, self->vk->vkCPUAlloc);
        return VK_ERROR_OUT_OF_POOL_MEMORY;
    }

    uint32_t heapIndex = self->memProps.memoryTypes[typeIndex].heapIndex;

    VkBlock* prev = NULL;
    VkBlock* cur = self->blocks;
    VkBlock* chosen = NULL;

    while(cur) {
        VkChunk* chunk = &self->chunks[cur->chunkIndex];
        if (chunk->heapIndex == heapIndex) {
            if (cur->size >= realSize) {
                chosen = cur;
                break;
            }
        }

        prev = cur;
        cur = cur->next;
    }

    if (!chosen) {
        if ((result = __dbc_vkFreelistNewChunk(self, typeIndex, realSize)) != VK_SUCCESS) {
            vkDestroyBuffer(self->vk->device, buffer, self->vk->vkCPUAlloc);
            return result;
        }

        // Created block is returned as the head of the list
        chosen = self->blocks;
        self->blocks = self->blocks->next;
    }
    else if (prev) {
        // We found a block in the middle, pop it out
        prev->next = cur->next;
    }
    else {
        // The first block matched, pop it out
        self->blocks = chosen->next;
    }

    size_t chunkIndex = chosen->chunkIndex;

    self->chunks[chunkIndex].allocationCount++;

    VkDeviceSize remaining = chosen->size - realSize;

    VkAllocatedBuffer buf = {
        .buffer = buffer,
        .allocation = {
            .devmem = self->chunks[chunkIndex].memory,
            .offset = chosen->offset,
            .size = realSize,
            .chunkIndex = chunkIndex
        }
    };

    vkBindBufferMemory(self->vk->device, buf.buffer, buf.allocation.devmem, buf.allocation.offset);

    if (remaining > 0) {
        chosen->offset += realSize;
        chosen->size -= realSize;

        chosen->next = self->blocks;
        self->blocks = chosen;
    }
    else {
        dbc_free(self->base.allocator, chosen);
    }

    *bufOut = buf;

    return VK_SUCCESS;
}

static ErrorCode __dbc_vkFreelistDestroyBuffer(VkAllocator* s, VkAllocatedBuffer* buffer) {
    VkFreelistAllocator* self = (VkFreelistAllocator*)s;

    if (buffer->buffer == VK_NULL_HANDLE) { return ERR_INVALID_STATE; }


    VkBlock* curBlock = self->blocks;

    while(curBlock) {
        if (curBlock->chunkIndex == buffer->allocation.chunkIndex) {
            if (buffer->allocation.offset + buffer->allocation.size == curBlock->offset) {
                curBlock->offset -= buffer->allocation.size;
                curBlock->size += buffer->allocation.size;
                goto freed;
            }
            else if (buffer->allocation.offset == curBlock->offset + curBlock->size) {
                curBlock->size += buffer->allocation.size;
                goto freed;
            }
        }

        curBlock = curBlock->next;
    }

    // Either the block was entirely consumed before, or we're not continuguous
    // with any existin free blocks
    VkBlock* newBlock = dbc_alloc(self->base.allocator, sizeof(VkBlock));
    if (!newBlock) { return ERR_ALLOC_FAIL; }

    *newBlock = (VkBlock){
        .chunkIndex = buffer->allocation.chunkIndex,
        .offset = buffer->allocation.offset,
        .size = buffer->allocation.size
    };

    newBlock->next = self->blocks;
    self->blocks = newBlock;

freed:
    vkDestroyBuffer(self->vk->device, buffer->buffer, self->vk->vkCPUAlloc);
    memset(buffer, 0, sizeof(*buffer));

    return ERR_SUCCESS;
}


/*

static ErrorCode __dbc_vkOneArenaInit(VkAllocator* s, DBCVulkanRenderer* vk) {
    VkOneArenaAllocator* self = (VkOneArenaAllocator*)s;

    self->vk = vk;

    vkGetPhysicalDeviceMemoryProperties(vk->physDev, &self->memProps);

    if (self->memProps.memoryHeapCount > 2) {
        VK_WARN("More than 2 memory heaps available, won't use more than 2");
    }

    for(size_t i = 0; i < MIN(2, self->memProps.memoryHeapCount); i++) {
        if (self->memProps.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) {
            // GPU VRAM
            self->gpuBytes = self->memProps.memoryHeaps[i].size;
        }
        else {
            // RAM
            self->cpuBytes = self->memProps.memoryHeaps[i].size;
        }
    }

    VK_TRACE("VRAM available: {bytes} (gpu), {bytes} (host)", self->gpuBytes, self->cpuBytes);

    VkPhysicalDeviceProperties devProps;
    vkGetPhysicalDeviceProperties(vk->physDev, &devProps);

    self->maxAllocations = devProps.limits.maxMemoryAllocationCount;
    self->granularity = devProps.limits.bufferImageGranularity;

    self->pageSize = self->granularity;

    while(self->gpuBytes / self->maxAllocations > self->pageSize) {
        self->pageSize *= 2;
    }

    self->alignment = devProps.limits.minMemoryMapAlignment;

    DBC_ASSERT(__dbc_isPowTwo(self->alignment), "GPU has an alignment that is not a power of two");

    self->pageSize = MAX(self->pageSize, DBC_VK_MIN_PAGE_SIZE);
    self->pageSize += self->pageSize % self->alignment;


    VK_TRACE("GPU memory properties:\n\tCalculated Page Size: {bytes}\n\tAlignment: {bytes}\n\tGranularity: {bytes}\n\tMax Allocations: {uint64_t}",
        self->pageSize,
        self->alignment,
        self->granularity,
        self->maxAllocations
    );

    return ERR_SUCCESS;
}

static void __dbc_vkOneArenaDeinit(VkAllocator* s) {
    VkOneArenaAllocator* self = (VkOneArenaAllocator*)s;

    VkChunkSegment* cur = self->chunks;
    VkChunkSegment* next = NULL;

    while(cur) {
        for(size_t i = 0; i < sizeof(cur->segments) / sizeof(cur->segments[0]); i++) {
            if (cur->segments[i].memory != VK_NULL_HANDLE) {
                vkFreeMemory(self->vk->device, cur->segments[i].memory, self->vk->vkCPUAlloc);
            }
        }

        next = cur->next;
        dbc_free(self->base.allocator, cur);
        cur = next;
    }

    dbc_free(self->base.allocator, self);
}

static uint32_t __dbc_findMemoryType(VkOneArenaAllocator* self, uint32_t typeFilter, VkMemoryPropertyFlags properties) {
    for(uint32_t i = 0; i < self->memProps.memoryTypeCount; i++) {
        if (typeFilter && (i << 1) && self->memProps.memoryTypes[i].propertyFlags & properties == properties) {
            return i;
        }
    }

    return UINT32_MAX;
}

static ErrorCode __dbc_vkOneArenaAllocChunk(VkOneArenaAllocator* self) {

}

static VkResult __dbc_vkOneArenaAllocBuffer(VkAllocator* s, VkBufferCreateInfo* createInfo, VkAllocationCreateInfo* allocInfo, VkAllocatedBuffer* bufOut) {
    VkOneArenaAllocator* self = (VkOneArenaAllocator*)s;

    ErrorCode code;
    VkResult result;

    VkBuffer buffer;

    if ((result = vkCreateBuffer(self->vk->device, createInfo, self->vk->vkCPUAlloc, &buffer)) != VK_SUCCESS) {
        VK_ERROR("Failed to create buffer");
        return result;
    }

    VkMemoryRequirements memReq = {0};
    vkGetBufferMemoryRequirements(self->vk->device, buffer, &memReq);

    DBC_ASSERT(self->alignment % memReq.alignment == 0, "Alignments don't match");

    uint32_t requiredMemProps = 0;
    if (allocInfo->usage == VK_MEM_USAGE_STATIC) {
        requiredMemProps = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    }
    else if (allocInfo->usage == VK_MEM_USAGE_DYNAMIC) {
        requiredMemProps = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    }
    else {
        return VK_ERROR_FORMAT_NOT_SUPPORTED; // Not exactly correct here, but the best for "hey, wrong params"
    }


    uint32_t heapIndex = __dbc_findMemoryType(self, memReq.memoryTypeBits, requiredMemProps);


    return ERR_NOT_IMPLEMENTED;
}
*/

VkAllocator* dbc_vkAllocatorInit(DBCAllocator* allocator, VkAllocationStrategy strat) {
    VkAllocator* vkalloc = NULL;

    switch(strat) {
        case VK_ALLOCATOR_DONT_CARE:
        case VK_ALLOCATOR_ONE_ARENA:
            vkalloc = dbc_alloc(allocator, sizeof(VkFreelistAllocator));
            if (!vkalloc) { return NULL; }
            memset(vkalloc, 0, sizeof(VkFreelistAllocator));
            break;
    }

    vkalloc->allocator = allocator;

    switch(strat) {
        case VK_ALLOCATOR_DONT_CARE:
        case VK_ALLOCATOR_ONE_ARENA:
            vkalloc->vtable = (VkAllocatorVtable){
                .init = __dbc_vkFreelistInit,
                .deinit = __dbc_vkFreelistDeinit,
                .allocBuffer = __dbc_vkFreelistBufferAlloc,
                .destroyBuffer = __dbc_vkFreelistDestroyBuffer
            };
            break;
    }


    return vkalloc;
}