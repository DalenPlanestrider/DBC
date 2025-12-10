#include "dbc/render/vulkan/vkallocator.h"
#include "dbc/render/vulkan/vkutilfuncs.h"
#include "dbc/render/vulkan/vkrenderer.h"
#include "dbc/core/core.h"

#define VK_VERBOSE(...) dbc_logWrite(self->parent->vklog, DBC_LOGLEVEL_VERBOSE, __VA_ARGS__)
#define VK_TRACE(...) dbc_logWrite(self->parent->vklog, DBC_LOGLEVEL_TRACE, __VA_ARGS__)
#define VK_INFO(...) dbc_logWrite(self->parent->vklog, DBC_LOGLEVEL_INFO, __VA_ARGS__)
#define VK_WARN(...) dbc_logWrite(self->parent->vklog, DBC_LOGLEVEL_WARN, __VA_ARGS__)
#define VK_ERROR(...) dbc_logWrite(self->parent->vklog, DBC_LOGLEVEL_ERROR, __VA_ARGS__)
#define VK_FATAL(...) dbc_logWrite(self->parent->vklog, DBC_LOGLEVEL_FATAL, __VA_ARGS__)

#ifndef DBC_VK_MIN_PAGE_SIZE
    #define DBC_VK_MIN_PAGE_SIZE KILOBYTES(4)
#endif

typedef struct {
    uint32_t heapIndex;
    VkDeviceMemory memory;
    VkDeviceSize pageCount;
} VkPage;

typedef struct {
    VkAllocator base;
    DBCAllocator* alloc;
    VkRenderer* parent;

    VkPhysicalDeviceMemoryProperties memProps;
    size_t gpuHeapIndex;
    size_t cpuHeapIndex;
    size_t gpuBytes;
    size_t cpuBytes;

    struct {
        VkDeviceSize maxAllocationSize;
        VkDeviceSize maxAllocations;
        VkDeviceSize granularity;
        VkDeviceSize memMapAlignment;
        VkDeviceSize calcPageSize;
    } limits;

    VkPage* pages;
    size_t pageCount;
    size_t pageCap;
} VkFreelist;

static bool dbc_isPowTwo(uint64_t x) {
    return x != 0 && ((x & (x - 1)) == 0);
}

ErrorCode __dbc_vkFreelistDetectHardwareInfo(VkFreelist* self) {
    vkGetPhysicalDeviceMemoryProperties(self->parent->global.physicalDeviceInfo.dev, &self->memProps);

    if (self->memProps.memoryHeapCount > 2) {
        VK_WARN("More than 2 VRAM heaps detected, only using the first 2");
    }

    for(size_t i = 0; i < MIN(2, self->memProps.memoryHeapCount); i++) {
        if (self->memProps.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) {
            self->gpuHeapIndex = i;
            self->gpuBytes = self->memProps.memoryHeaps[i].size;
        }
        else {
            self->cpuHeapIndex = i;
            self->cpuBytes = self->memProps.memoryHeaps[i].size;
        }
    }

    VK_TRACE("VRAM: {bytes} (gpu), {bytes} (host)", self->gpuBytes, self->cpuBytes);

    if (self->gpuBytes == 0) {
        dbc_free(self->alloc, self->pages);
        dbc_free(self->alloc, self);
        dbc_logWrite(self->parent->vklog, DBC_LOGLEVEL_ERROR, "Failed to retrieve a device-local heap");
        return ERR_BAD_ENVIRON;
    }

    VkPhysicalDeviceMaintenance3Properties physDevMaintProps = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_3_PROPERTIES
    };

    VkPhysicalDeviceProperties2 devProps = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
        .pNext = &physDevMaintProps
    };

    vkGetPhysicalDeviceProperties2(self->parent->global.physicalDeviceInfo.dev, &devProps);

    self->limits.maxAllocationSize = physDevMaintProps.maxMemoryAllocationSize;
    self->limits.maxAllocations = devProps.properties.limits.maxMemoryAllocationCount;
    self->limits.granularity = devProps.properties.limits.bufferImageGranularity;
    self->limits.memMapAlignment = devProps.properties.limits.minMemoryMapAlignment;

    self->limits.calcPageSize = self->limits.granularity;
    while(self->gpuBytes / self->limits.maxAllocations > self->limits.calcPageSize) {
        self->limits.calcPageSize *= 2;
    }

    self->limits.calcPageSize = CLAMP(self->limits.calcPageSize, DBC_VK_MIN_PAGE_SIZE, self->limits.memMapAlignment);

    DBC_ASSERT(dbc_isPowTwo(self->limits.memMapAlignment), "Alignment is not a power of 2");

    if (self->gpuBytes / self->limits.maxAllocations > self->limits.maxAllocationSize) {
        VK_WARN("The driver's max allocation count and max alloc size means it's impossible to allocate the whole gpu memory???");
    }

    static_assert(sizeof(VkDeviceSize) == sizeof(size_t), "VkDeviceSize wrong size");
    VK_VERBOSE("GPU memory properties:\n\tMax Alloc Size: {bytes}\n\tMax Alloc Count: {size_t}\n\tGranularity: {bytes}\n\tCalc Page Size: {bytes}\n\tMap Alignment: {bytes}",
        self->limits.maxAllocationSize,
        self->limits.maxAllocations,
        self->limits.granularity,
        self->limits.calcPageSize,
        self->limits.memMapAlignment
    );

    return ERR_SUCCESS;
}

ErrorCode dbc_vkFreelistAllocatorInit(VkRenderer* renderer, VkAllocator** allocatorOut) {
    return ERR_NOT_IMPLEMENTED;
    VkFreelist* freelist = dbc_alloc(renderer->alloc, sizeof(VkFreelist));
    if (!freelist) { return ERR_ALLOC_FAIL; }

    memset(freelist, 0, sizeof(*freelist));
    freelist->alloc = renderer->alloc;
    freelist->parent = renderer;

    freelist->pages = dbc_alloc(freelist->alloc, sizeof(VkPage) * 10);
    if (!freelist->pages) {
        dbc_free(freelist->alloc, freelist);
        return ERR_ALLOC_FAIL;
    }

    memset(freelist->pages, 0, sizeof(VkPage) * 10);

    freelist->base = (VkAllocator){

    };

    ErrorCode code;
    if ((code = __dbc_vkFreelistDetectHardwareInfo(freelist))) {
        dbc_free(freelist->alloc, freelist->pages);
        dbc_free(freelist->alloc, freelist);
        return code;
    }

    *allocatorOut = (VkAllocator*)freelist;
    return ERR_SUCCESS;
}

#if DBC_LIBRARY_VMA_PRESENT
#include <vk_mem_alloc.h>

typedef struct {
    VkAllocator base;
    DBCAllocator* alloc;
    VmaAllocator vmaAlloc;
} VMAAllocator;

typedef struct {
    VmaAllocationInfo info;
    VmaAllocation allocation;
} VMAData;



ErrorCode __dbc_vmaBufferAlloc(VkAllocator* s, VkAllocCreateInfo* info, VkAllocBuffer* bufferOut) {
    VMAAllocator* self = (VMAAllocator*)s;

    VmaAllocationCreateInfo allocationCreateInfo = {
        .usage = info->location == VK_MEMORY_LOCATION_HOST ? VMA_MEMORY_USAGE_AUTO_PREFER_HOST : VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        .flags = info->location == VK_MEMORY_LOCATION_HOST ? VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT : 0,
    };

    // VkAllocBuffer is binary compatible with VMAData, which is just typedef struct { VmaAllocationInfo info; VmaAllocation allocation; } VMAData;
    VMAData *data = (VMAData*)&bufferOut->allocation;

    VkResult result = vmaCreateBuffer(
        self->vmaAlloc,
        &info->buffer,
        &allocationCreateInfo,
        &bufferOut->buffer,
        &data->allocation,
        &data->info);

    if (result != VK_SUCCESS) {
        return dbc_vkErrToDBCErr(result);
    }

    return ERR_SUCCESS;
}

ErrorCode __dbc_vmaBufferRealloc(VkAllocator* s, VkAllocCreateInfo* info, VkAllocBuffer* bufferOut) {
    VkAllocBuffer newBuf;
    ErrorCode code;

    if ((code = s->allocBuffer(s, info, &newBuf))) { return code; }
    s->freeBuffer(s, bufferOut);

    *bufferOut = newBuf;
    return ERR_SUCCESS;
}

void __dbc_vmaBufferFree(VkAllocator* s, VkAllocBuffer* buffer) {
    if (buffer->allocation.deviceMemory == VK_NULL_HANDLE || buffer->allocation.size == 0) { return; }

    VMAAllocator* self = (VMAAllocator*)s;

    VMAData* data = (VMAData*)&buffer->allocation;

    vmaDestroyBuffer(self->vmaAlloc, buffer->buffer, data->allocation);
}

ErrorCode __dbc_vmaImageAlloc(VkAllocator* s, VkAllocCreateInfo* info, VkAllocImage* imageOut) {

}

void __dbc_vmaImageFree(VkAllocator* s, VkAllocImage* image) {

}

void __dbc_vmaDeinit(VkAllocator* s) {
    VMAAllocator* self = (VMAAllocator*)s;

    vmaDestroyAllocator(self->vmaAlloc);
    dbc_free(self->alloc, self);
}

#endif

ErrorCode dbc_vkVMAAllocatorInit(VkRenderer* renderer, VkAllocator** allocatorOut) {
#if !DBC_LIBRARY_VMA_PRESENT
    return ERR_COMPILED_WITHOUT_SUPPORT;
#else
    VMAAllocator* vma = dbc_alloc(renderer->alloc, sizeof(VMAAllocator));
    if (!vma) { return ERR_ALLOC_FAIL; }

    vma->alloc = renderer->alloc;

    VmaVulkanFunctions funcs = {
        .vkGetInstanceProcAddr = vkGetInstanceProcAddr,
        .vkGetDeviceProcAddr = vkGetDeviceProcAddr
    };

    VmaAllocatorCreateInfo createInfo = {
        .physicalDevice = renderer->global.physicalDeviceInfo.dev,
        .device = renderer->global.device,
        .pAllocationCallbacks = renderer->global.cpualloc,
        .instance = renderer->global.instance,
        .pVulkanFunctions = &funcs
    };

    if (vmaCreateAllocator(&createInfo, &vma->vmaAlloc) != VK_SUCCESS) {
        dbc_free(vma->alloc, vma);
        return ERR_LIBRARY_CALL_FAIL;
    }

    vma->base = (VkAllocator){
        .allocBuffer = __dbc_vmaBufferAlloc,
        .reallocBuffer = __dbc_vmaBufferRealloc,
        .freeBuffer = __dbc_vmaBufferFree,
        .deinit = __dbc_vmaDeinit
    };

    *allocatorOut = (VkAllocator*)vma;

    dbc_logWrite(renderer->vklog, DBC_LOGLEVEL_INFO, "Selected VMA as allocator");
    return ERR_SUCCESS;
#endif
}
