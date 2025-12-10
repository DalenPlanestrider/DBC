#include "dbc/render/vulkan/vkallocator.h"
#include "dbc/render/vulkan/vksystem.h"
#include "dbc/render/vulkan/vklog.h"
#include "dbc/core/allocator.h"

#if 1

#if DBC_LIBRARY_VMA_STATIC
#include <vk_mem_alloc.h>

typedef struct {
    DBCVkAllocator base;
    VmaAllocator allocator;
} DBCVMAAllocator;

static void mapVMAToDBCAllocation(VmaAllocationInfo* info, VmaAllocation* allocation, DBCVkAllocation* dbcVkAllocation) {
    memcpy(dbcVkAllocation, info, sizeof(*info));

    uint8_t* ptr = (uint8_t*)&dbcVkAllocation->padding;

    memcpy(ptr, allocation, sizeof(*allocation));
}

static void mapDBCToVMAAllocation(VmaAllocationInfo* info, VmaAllocation* allocation, DBCVkAllocation* dbcVkAllocation) {
    memcpy(info, dbcVkAllocation, sizeof(*info));

    uint8_t* ptr = (uint8_t*)&dbcVkAllocation->padding;

    memcpy(allocation, ptr, sizeof(*allocation));
}

static ErrorCode dbc_vkVMAInit(DBCVkAllocator* s) {
    DBCVMAAllocator* self = (DBCVMAAllocator*)s;
    DBCVkSystem* system = self->base.parent;

    VkResult result;

    VmaVulkanFunctions functions = {
        .vkGetPhysicalDeviceProperties = vkGetPhysicalDeviceProperties,
        .vkGetPhysicalDeviceMemoryProperties = vkGetPhysicalDeviceMemoryProperties,
        .vkAllocateMemory = vkAllocateMemory,
        .vkFreeMemory = vkFreeMemory,
        .vkMapMemory = vkMapMemory,
        .vkUnmapMemory = vkUnmapMemory,
        .vkFlushMappedMemoryRanges = vkFlushMappedMemoryRanges,
        .vkInvalidateMappedMemoryRanges = vkInvalidateMappedMemoryRanges,
        .vkBindBufferMemory = vkBindBufferMemory,
        .vkBindImageMemory = vkBindImageMemory,
        .vkGetBufferMemoryRequirements = vkGetBufferMemoryRequirements,
        .vkGetBufferMemoryRequirements2KHR = vkGetBufferMemoryRequirements2KHR,
        .vkGetImageMemoryRequirements = vkGetImageMemoryRequirements,
        .vkGetImageMemoryRequirements2KHR = vkGetImageMemoryRequirements2KHR,
        .vkCreateBuffer = vkCreateBuffer,
        .vkDestroyBuffer = vkDestroyBuffer,
        .vkCreateImage = vkCreateImage,
        .vkDestroyImage = vkDestroyImage,
        .vkCmdCopyBuffer = vkCmdCopyBuffer,
    };

    VmaAllocatorCreateInfo info = {
        .instance = system->instance,
        .device = system->device,
        .physicalDevice = system->physicalDeviceInfo.physicalDevice,
        .pAllocationCallbacks = system->cpuAllocator,
        .vulkanApiVersion = VK_API_VERSION_1_3,
        .pVulkanFunctions = &functions
    };

    if ((result = vmaCreateAllocator(&info, &self->allocator))) {
        return dbc_vkErrToDBCErr(result);
    }

    return ERR_SUCCESS;
}

static void dbc_vkVMADeinit(DBCVkAllocator* s) {
    DBCVMAAllocator* self = (DBCVMAAllocator*)s;
    vmaDestroyAllocator(self->allocator);

    DBCAllocator* a = self->base.parent->base.allocator;
    memset(self, 0, sizeof(*self));

    dbc_free(a, self);
}

static ErrorCode dbc_vkVMAAllocBuffer(DBCVkAllocator* s, const DBCVkBufferAllocationInfo* info, DBCVkBuffer* bufferOut) {
    DBCVMAAllocator* self = (DBCVMAAllocator*)s;

    VkResult result;
    ErrorCode code;

    VkBufferCreateInfo bufferCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = info->bufferSize,
        .usage = info->bufferUsage
    };

    VmaAllocationCreateInfo allocationCreateInfo = {};

    switch(info->memoryLocation) {
        case DBCVK_MEMORY_LOCATION_DEVICE:
            allocationCreateInfo.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
            break;
        case DBCVK_MEMORY_LOCATION_HOST:
            allocationCreateInfo.usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
            allocationCreateInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
            break;
    }

    VmaAllocation allocation;
    VmaAllocationInfo allocationInfo;

    if ((result = vmaCreateBuffer(self->allocator, &bufferCreateInfo, &allocationCreateInfo, &bufferOut->buffer, &allocation, &allocationInfo))) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(s->parent, "Failed to allocate buffer: {vkresult} {code}", result, code);
        return code;
    }

    mapVMAToDBCAllocation(&allocationInfo, &allocation, &bufferOut->allocation);

    return ERR_SUCCESS;
}

static void dbc_vkVMAFreeBuffer(DBCVkAllocator* s, DBCVkBuffer* buffer) {
    DBCVMAAllocator* self = (DBCVMAAllocator*)s;

    VmaAllocation allocation;
    VmaAllocationInfo allocationInfo;

    mapDBCToVMAAllocation(&allocationInfo, &allocation, &buffer->allocation);

    if (!allocation) { return; }

    vmaDestroyBuffer(self->allocator, buffer->buffer, allocation);
    memset(buffer, 0, sizeof(*buffer));
}

static ErrorCode dbc_vkVMAMapBuffer(DBCVkAllocator* s, DBCVkBuffer* buffer, void** dataOut) {
    DBCVMAAllocator* self = (DBCVMAAllocator*)s;

    VmaAllocation allocation;
    VmaAllocationInfo allocationInfo;

    mapDBCToVMAAllocation(&allocationInfo, &allocation, &buffer->allocation);
    return dbc_vkErrToDBCErr(vmaMapMemory(self->allocator, allocation, dataOut));
}

static void dbc_vkVMAUnmapBuffer(DBCVkAllocator* s, DBCVkBuffer* buffer) {
    DBCVMAAllocator* self = (DBCVMAAllocator*)s;

    VmaAllocation allocation;
    VmaAllocationInfo allocationInfo;

    mapDBCToVMAAllocation(&allocationInfo, &allocation, &buffer->allocation);

    vmaUnmapMemory(self->allocator, allocation);
}

static ErrorCode dbc_vkVMAAllocImage(DBCVkAllocator* s, const DBCVkImageAllocationInfo* info, DBCVkImage* imageOut) {
    DBCVMAAllocator* self = (DBCVMAAllocator*)s;

    VkResult result;

    VkImageCreateInfo imageCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .extent = {
            .width = info->imageDimensions.width,
            .height = info->imageDimensions.height == 0 ? 1 : info->imageDimensions.height,
            .depth =info->imageDimensions.depth == 0 ? 1 : info->imageDimensions.depth,
        },
        .mipLevels = 1,
        .arrayLayers = 1,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        .usage = info->imageUsage,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .samples = VK_SAMPLE_COUNT_1_BIT
    };

    if (info->imageDimensions.depth > 0) { imageCreateInfo.imageType = VK_IMAGE_TYPE_3D; }
    else if (info->imageDimensions.height > 0) { imageCreateInfo.imageType = VK_IMAGE_TYPE_2D; }
    else if (info->imageDimensions.width > 0) { imageCreateInfo.imageType = VK_IMAGE_TYPE_1D; }
    else {
        return ERR_ILLEGAL_PARAMS;
    }

    switch(info->imageChannels) {
        case 1: imageCreateInfo.format = VK_FORMAT_R8_SRGB; break;
        case 2: imageCreateInfo.format = VK_FORMAT_R8G8_SRGB; break;
        case 3: imageCreateInfo.format = VK_FORMAT_R8G8B8_SRGB; break;
        case 4: imageCreateInfo.format = VK_FORMAT_R8G8B8A8_SRGB; break;
        default: return ERR_ILLEGAL_PARAMS;
    }

    VmaAllocationCreateInfo allocationCreateInfo = {
        .requiredFlags = VMA_MEMORY_USAGE_GPU_ONLY,
    };

    VmaAllocation allocation;
    VmaAllocationInfo allocationInfo;

    if ((result = vmaCreateImage(self->allocator, &imageCreateInfo, &allocationCreateInfo, &imageOut->image, &allocation, &allocationInfo))) {
        return dbc_vkErrToDBCErr(result);
    }

    mapVMAToDBCAllocation(&allocationInfo, &allocation, &imageOut->allocation);
    return ERR_SUCCESS;
}

static void dbc_vkVMAFreeImage(DBCVkAllocator* s, DBCVkImage* image) {
    DBCVMAAllocator* self = (DBCVMAAllocator*)s;

    if (image->allocation.size == 0) { return; }

    VmaAllocation allocation;
    VmaAllocationInfo allocationInfo;

    mapDBCToVMAAllocation(&allocationInfo, &allocation, &image->allocation);

    vmaDestroyImage(self->allocator, image->image, allocation);
    memset(image, 0, sizeof(*image));
}


DBCOptPointer dbc_vkAllocatorVMA(DBCVkSystem* system) {
    DBCVMAAllocator* allocator = dbc_alloc(system->base.allocator, sizeof(DBCVMAAllocator));
    if (!allocator) { return (DBCOptPointer){ .code = ERR_ALLOC_FAIL }; }

    memset(allocator, 0, sizeof(*allocator));

    allocator->base.parent = system;
    allocator->base.vtable = (DBCVkAllocatorVtable){
        .init = dbc_vkVMAInit,
        .deinit = dbc_vkVMADeinit,

        .allocateBuffer = dbc_vkVMAAllocBuffer,
        .freeBuffer = dbc_vkVMAFreeBuffer,
        .mapBuffer = dbc_vkVMAMapBuffer,
        .unmapBuffer = dbc_vkVMAUnmapBuffer,

        .allocateImage = dbc_vkVMAAllocImage,
        .freeImage = dbc_vkVMAFreeImage,
    };

    return (DBCOptPointer){
        .valid = true,
        .pointer = allocator
    };
}
#else
DBCOptPointer dbc_vkAllocatorVMA(DBCVkSystem* system) {
    return (DBCOptPointer){ .code = ERR_COMPILED_WITHOUT_SUPPORT };
}
#endif

typedef struct DBCPassthroughAllocator {
    DBCVkAllocator base;
} DBCPassthroughAllocator;

ErrorCode dbc_vkPassthroughInit(DBCVkAllocator* self) { return ERR_SUCCESS; }
void dbc_vkPassthroughDeinit(DBCVkAllocator* self) {
    dbc_free(self->parent->base.allocator, self);
}

ErrorCode dbc_vkPassthroughAllocBuffer(DBCVkAllocator* self, const DBCVkBufferAllocationInfo* info, DBCVkBuffer* bufferOut) {
    DBCVkSystem* system = self->parent;
    ErrorCode code = ERR_SUCCESS;
    VkResult result = VK_SUCCESS;

    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;

    VkBufferCreateInfo bufferCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = info->bufferSize,
        .usage = info->bufferUsage,
    };

    if ((result = vkCreateBuffer(system->device, &bufferCreateInfo, system->cpuAllocator, &buffer))) {
        code = dbc_vkErrToDBCErr(result);
        goto end;
    }

    uint32_t compositeFlags = info->requiredFlags;
    switch (info->memoryLocation) {
        case DBCVK_MEMORY_LOCATION_HOST: compositeFlags |= (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT); break;
        case DBCVK_MEMORY_LOCATION_DEVICE: compositeFlags |= VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT; break;
        default:
            code = ERR_UNHANDLED_CASE;
            goto end;
    }

    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(system->device, buffer, &memRequirements);

    VkPhysicalDeviceMemoryProperties memProperties;
    vkGetPhysicalDeviceMemoryProperties(system->physicalDeviceInfo.physicalDevice, &memProperties);

    int32_t memTypeIndex = -1;

    for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
        if (memRequirements.memoryTypeBits & (i << 1) && (memProperties.memoryTypes[i].propertyFlags & compositeFlags) == compositeFlags) {
            memTypeIndex = i;
            break;
        }
    }

    if (memTypeIndex == -1) {
        code = ERR_NO_SUITABLE_MEMORY;
        goto end;
    }

    VkMemoryAllocateInfo allocInfo = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = memRequirements.size,
        .memoryTypeIndex =  memTypeIndex,
    };

    if ((result = vkAllocateMemory(system->device, &allocInfo, system->cpuAllocator, &memory))) {
        code = dbc_vkErrToDBCErr(result);
        goto end;
    }

    if ((result = vkBindBufferMemory(system->device, buffer, memory, 0))) {
        code = dbc_vkErrToDBCErr(result);
        goto end;
    }

    *bufferOut = (DBCVkBuffer) {
        .buffer = buffer,
        .allocation = {
            .offset = 0,
            .size = memRequirements.size,
            .deviceMemory = memory,
            .memoryType = memTypeIndex
        }
    };

end:
    if (code) {
        if (memory != VK_NULL_HANDLE) {
            vkFreeMemory(system->device, memory, system->cpuAllocator);
        }

        if (buffer != VK_NULL_HANDLE) {
            vkDestroyBuffer(system->device, buffer, system->cpuAllocator);
        }
    }

    return code;
}

void dbc_vkPassthroughFreeBuffer(DBCVkAllocator* self, DBCVkBuffer* buffer) {
    if (buffer->buffer == VK_NULL_HANDLE) {
        return;
    }

    DBCVkSystem* system = self->parent;

    vkDestroyBuffer(system->device, buffer->buffer, system->cpuAllocator);
    vkFreeMemory(system->device, buffer->allocation.deviceMemory, system->cpuAllocator);

    memset(buffer, 0, sizeof(DBCVkBuffer));
}

ErrorCode dbc_vkPassthroughMapBuffer(DBCVkAllocator* self, DBCVkBuffer* buffer, void** dataOut) {
    DBCVkSystem* system = self->parent;
    if (buffer->buffer == VK_NULL_HANDLE) {
        return ERR_INVALID_STATE;
    }

    return dbc_vkErrToDBCErr(vkMapMemory(system->device, buffer->allocation.deviceMemory, 0, buffer->allocation.size, 0, dataOut));
}

void dbc_vkPassthroughUnmapBuffer(DBCVkAllocator* self, DBCVkBuffer* buffer) {
    if (buffer->buffer == VK_NULL_HANDLE) {
        return;
    }

    DBCVkSystem* system = self->parent;
    vkUnmapMemory(system->device, buffer->allocation.deviceMemory);
}

ErrorCode dbc_vkPassthroughAllocImage(DBCVkAllocator* self, const DBCVkImageAllocationInfo* info, DBCVkImage* imageOut) {
    DBCVkSystem* system = self->parent;
    VkResult result;
    ErrorCode code = ERR_SUCCESS;

    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkImage image = VK_NULL_HANDLE;

    VkImageType imageType;

    if (info->imageDimensions.width > 0) {
        if (info->imageDimensions.height > 0) {
            if (info->imageDimensions.depth > 0) {
                imageType = VK_IMAGE_TYPE_3D;
            }
            else {
                imageType = VK_IMAGE_TYPE_2D;
            }
        }
        else {
            imageType = VK_IMAGE_TYPE_1D;
        }
    }
    else {
        code = ERR_ILLEGAL_PARAMS;
        goto end;
    }

    VkFormat imageFormat;
    switch (info->imageChannels) {
        case 1: imageFormat = VK_FORMAT_R8_SRGB; break;
        case 2: imageFormat = VK_FORMAT_R8G8_SRGB; break;
        case 3: imageFormat = VK_FORMAT_R8G8B8_SRGB; break;
        case 4: imageFormat = VK_FORMAT_R8G8B8A8_SRGB; break;
        default:
            code = ERR_ILLEGAL_PARAMS;
            goto end;
    }

    VkImageCreateInfo createInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = imageType,
        .format = imageFormat,
        .extent = {
            .width = info->imageDimensions.width,
            .height = info->imageDimensions.height > 0 ? info->imageDimensions.height : 1,
            .depth = info->imageDimensions.depth > 0 ? info->imageDimensions.depth : 1,
        },
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        .arrayLayers = 1,
        .mipLevels = 1,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = info->imageUsage | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };

    if ((result = vkCreateImage(system->device, &createInfo, system->cpuAllocator, &image))) {
        code = dbc_vkErrToDBCErr(result);
        goto end;
    }

    uint32_t compositeFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | info->requiredFlags;

    VkMemoryRequirements memRequirements;
    vkGetImageMemoryRequirements(system->device, image, &memRequirements);

    VkPhysicalDeviceMemoryProperties memProperties;
    vkGetPhysicalDeviceMemoryProperties(system->physicalDeviceInfo.physicalDevice, &memProperties);

    int32_t memTypeIndex = -1;

    for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
        if (memRequirements.memoryTypeBits & (i << 1) && (memProperties.memoryTypes[i].propertyFlags & compositeFlags) == compositeFlags) {
            memTypeIndex = i;
            break;
        }
    }

    if (memTypeIndex == -1) {
        code = ERR_NO_SUITABLE_MEMORY;
        goto end;
    }
    VkMemoryAllocateInfo allocInfo = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = memRequirements.size,
        .memoryTypeIndex =  memTypeIndex,
    };

    if ((result = vkAllocateMemory(system->device, &allocInfo, system->cpuAllocator, &memory))) {
        code = dbc_vkErrToDBCErr(result);
        goto end;
    }

    if ((result = vkBindImageMemory(system->device, image, memory, 0))) {
        code = dbc_vkErrToDBCErr(result);
        goto end;
    }

    *imageOut = (DBCVkImage) {
        .image = image,
        .allocation = {
            .offset = 0,
            .size = memRequirements.size,
            .deviceMemory = memory,
            .memoryType = memTypeIndex
        }
    };

end:
    if (code) {
        if (memory != VK_NULL_HANDLE) {
            vkFreeMemory(system->device, memory, system->cpuAllocator);
        }

        if (image != VK_NULL_HANDLE) {
            vkDestroyImage(system->device, image, system->cpuAllocator);
        }
    }

    return code;
}

void dbc_vkPassthroughFreeImage(DBCVkAllocator* self, DBCVkImage* image) {
    if (image->image == VK_NULL_HANDLE) {
        return;
    }

    DBCVkSystem* system = self->parent;

    vkDestroyImage(system->device, image->image, system->cpuAllocator);
    vkFreeMemory(system->device, image->allocation.deviceMemory, system->cpuAllocator);

    memset(image, 0, sizeof(DBCVkBuffer));
}


DBCOptPointer dbc_vkAllocatorPassthrough(DBCVkSystem* system) {
    bool requirements[] = {
        system->physicalDeviceInfo.properties.limits.maxMemoryAllocationCount >= UINT32_MAX / 2,
        system->physicalDeviceInfo.properties.limits.bufferImageGranularity <= system->physicalDeviceInfo.properties.limits.minStorageBufferOffsetAlignment
    };

    if (!dbc_allBool(requirements)) {
        return (DBCOptPointer){ .code = ERR_BAD_ENVIRON };
    }

    DBCPassthroughAllocator* alloc = dbc_alloc(system->base.allocator, sizeof(DBCPassthroughAllocator));
    if (!alloc) { return (DBCOptPointer){ .code = ERR_ALLOC_FAIL }; }
    memset(alloc, 0, sizeof(*alloc));

    alloc->base = (DBCVkAllocator){
        .parent = system,
        .vtable = {
            .init = dbc_vkPassthroughInit,
            .deinit = dbc_vkPassthroughDeinit,
            .allocateBuffer = dbc_vkPassthroughAllocBuffer,
            .freeBuffer = dbc_vkPassthroughFreeBuffer,
            .allocateImage = dbc_vkPassthroughAllocImage,
            .freeImage = dbc_vkPassthroughFreeImage,
            .mapBuffer = dbc_vkPassthroughMapBuffer,
            .unmapBuffer = dbc_vkPassthroughUnmapBuffer,
        }
    };

    return (DBCOptPointer){
        .valid = true,
        .pointer = alloc
    };
}


DBCOptPointer dbc_vkAllocatorFreelist(DBCVkSystem* system) { return (DBCOptPointer){ .code = ERR_NOT_IMPLEMENTED }; }
DBCOptPointer dbc_vkAllocatorArena(DBCVkSystem* system) { return (DBCOptPointer){ .code = ERR_NOT_IMPLEMENTED }; }


#else

#ifndef DBC_VK_MIN_PAGE_SIZE
    #define DBC_VK_MIN_PAGE_SIZE KILOBYTES(4)
#endif

#define VK_VERBOSE(log, ...) dbc_logWrite(log, DBC_LOGLEVEL_VERBOSE, __VA_ARGS__)
#define VK_TRACE(log, ...) dbc_logWrite(log, DBC_LOGLEVEL_TRACE, __VA_ARGS__)
#define VK_INFO(log, ...) dbc_logWrite(log, DBC_LOGLEVEL_INFO, __VA_ARGS__)
#define VK_WARN(log, ...) dbc_logWrite(log, DBC_LOGLEVEL_WARN, __VA_ARGS__)
#define VK_ERROR(log, ...) dbc_logWrite(log, DBC_LOGLEVEL_ERROR, __VA_ARGS__)


struct VkChunk;
typedef struct VkChunk VkChunk;

struct VkChunk {
    uint32_t pageIndex;
    VkDeviceSize offset, size;
    VkChunk* next;
    VkChunk* prev;
};

typedef struct {
    uint32_t heapIndex;
    VkDeviceMemory memory;
    VkDeviceSize pageCount;
    VkChunk* chunks;
} VkPage;


typedef struct {
    DBCVkAllocator base;
    DBCAllocator* alloc;
    DBCLog log;

    DBCPoolAllocator chunkAllocator;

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

    VkChunk** chunkLists;
    size_t chunkListCount;
} DBCVkFreelist;

static bool dbc_isPowTwo(uint64_t x) {
    return x != 0 && ((x & (x - 1)) == 0);
}

static size_t dbc_powTwoExponent(size_t n) {
    #if DBC_COMPILER_GCC || DBC_COMPILER_CLANG
    return __builtin_ctzll(n);
    #else
    for(size_t i = 0; i < sizeof(size_t) * 8; i++) {
        if (n & (1u << i)) {
            return i;
        }
    }

    return 0;
    #endif
}

static size_t dbc_nextPowerOfTwo(size_t n) {
    if (n == 0) return 1;
    n--;
    for (size_t i = 1; i < sizeof(size_t) * 8; i *= 2) {
        n |= n >> i;
    }
    return n + 1;
}

ErrorCode dbc_vkFreelistInit(DBCVkAllocator* s) {
    DBCVkFreelist* self = (DBCVkAllocator*)s;
    ErrorCode code;

    self->alloc = self->base.parent->base.allocator;
    self->log = self->base.parent->vklog;

    if ((code = dbc_poolAllocator(&self->chunkAllocator, sizeof(VkChunk), 1000, true))) {
        return code;
    }

    vkGetPhysicalDeviceMemoryProperties(self->base.parent->physicalDeviceInfo.device, &self->memProps);

    if (self->memProps.memoryHeapCount > 2) {
        VK_WARN(self->log, "More than 2 VRAM heaps detected, only using the first 2");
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

    VK_TRACE(self->log, "VRAM: {bytes} (gpu), {bytes} (host)", self->gpuBytes, self->cpuBytes);

    if (self->gpuBytes == 0) {
        dbc_free(self->alloc, self->pages);
        dbc_free(self->alloc, self);
        VK_ERROR(self->log, "Failed to retrieve a device-local heap");
        return ERR_BAD_ENVIRON;
    }

    VkPhysicalDeviceMaintenance3Properties physDevMaintProps = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_3_PROPERTIES
    };

    VkPhysicalDeviceProperties2 devProps = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
        .pNext = &physDevMaintProps
    };

    vkGetPhysicalDeviceProperties2(self->base.parent->physicalDeviceInfo.device, &devProps);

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
        VK_WARN(self->log, "The driver's max allocation count and max alloc size means it's impossible to allocate the whole gpu memory???");
    }

    static_assert(sizeof(VkDeviceSize) == sizeof(size_t), "VkDeviceSize wrong size");
    VK_TRACE(
        self->log,
        "GPU memory properties:\n\tMax Alloc Size: {bytes}\n\tMax Alloc Count: {size_t}\n\tGranularity: {bytes}\n\tCalc Page Size: {bytes}\n\tMap Alignment: {bytes}",
        self->limits.maxAllocationSize,
        self->limits.maxAllocations,
        self->limits.granularity,
        self->limits.calcPageSize,
        self->limits.memMapAlignment
    );

    return ERR_SUCCESS;
}

void dbc_vkFreelistDeinit(DBCVkAllocator* s) {
    DBCVkFreelist* self = (DBCVkAllocator*)s;

    dbc_free(self->alloc, self->pages);
    dbc_free(self->alloc, self);
}

ErrorCode dbc_vkFreelistAllocImage(DBCVkAllocator* s, const DBCVkAllocationInfo* info, DBCVkImage* imageOut) {
    DBCVkFreelist* self = (DBCVkFreelist*)s;

    size_t requiredSize =
        info->imageDimensions.width * info->imageDimensions.height * (info->imageDimensions.depth == 0 ? 1 : info->imageDimensions.depth);

    if (self->limits.granularity > 1) {
        requiredSize += self->limits.granularity;
    }


}

ErrorCode dbc_vkFreelistAllocBuffer(DBCVkAllocator* s, const DBCVkAllocationInfo* info, DBCVkBuffer* bufferOut) {
    DBCVkFreelist* self = (DBCVkFreelist*)s;
    ErrorCode code = ERR_SUCCESS;
    VkResult result;

    size_t requiredSize = info->bufferSize;

    if (self->limits.granularity > 1) {
        requiredSize += self->limits.granularity;
    }

    requiredSize = dbc_nextPowerOfTwo(requiredSize);

    VkChunk* foundChunk = NULL;

    if (requiredSize >= self->limits.calcPageSize) {

    }
    else {
        size_t index = dbc_powTwoExponent(requiredSize);


        if (index >= self->chunkListCount) {
            size_t size = self->chunkListCount * sizeof(*self->chunkLists);
            size_t target = self->chunkListCount == 0 ? 16 : self->chunkListCount * 2;

            VkChunk** newLists = dbc_allocOrResize(self->alloc, self->chunkLists, size, target * sizeof(*self->chunkLists));
            if (!newLists) {
                code = ERR_ALLOC_FAIL;
                goto end;
            }

            self->chunkLists = newLists;
            self->chunkListCount = target;
        }

        VkChunk* list = self->chunkLists[index];

        if (!list) {
            // Allocate page(s), populate the list
        }

        foundChunk = list;
        self->chunkLists[index] = foundChunk->next;

        // handle page and the chunk size/offsets
        //
    }



    VkBufferCreateInfo bufferCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = info->bufferSize,
        .usage = info->bufferUsage,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE
    };

    if ((result = vkCreateBuffer(self->base.parent->device, &bufferCreateInfo, self->base.parent->cpuAllocator, &bufferOut->buffer))) {
        code = dbc_vkErrToDBCErr(result);
        goto end;
    }

    // bind the buffer memory

    bufferOut->allocation.size = info->bufferSize;
    bufferOut->allocation.deviceMemory = self->pages[foundChunk->pageIndex].memory;
    bufferOut->allocation.memoryType = self->pages[foundChunk->pageIndex].heapIndex;
    bufferOut->allocation.offset = foundChunk->offset;

    static_assert(sizeof(bufferOut->allocation.padding) >= sizeof(foundChunk), "Insufficient padding to store a pointer");
    memcpy(bufferOut->allocation.padding, &foundChunk, sizeof(foundChunk));

end:
    return code;
}

DBCVkAllocator* dbc_vkAllocFreelist(DBCVkSystem* system) {
    DBCVkFreelist* freelist = dbc_alloc(system->base.allocator, sizeof(DBCVkFreelist));
    if (!freelist) { return NULL; }

    freelist->base.parent = system;
    freelist->base.vtable = (DBCVkAllocatorVtable){
        .init = dbc_vkFreelistInit,
        .deinit = dbc_vkFreelistDeinit,
        .allocateImage = dbc_vkFreelistAllocImage,
        .allocateBuffer = dbc_vkFreelistAllocBuffer,
    };

    return (DBCVkAllocator*)freelist;
}

DBCVkAllocator* dbc_vkArenaAllocator(DBCVkSystem* system) {
    return NULL;
}
#endif