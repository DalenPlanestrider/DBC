#ifndef DBC_VKALLOCATOR_H
#define DBC_VKALLOCATOR_H

#include "dbc/core/log.h"

#include "dbc/render/vulkan/vkresource.h"
#include "dbc/render/vulkan/vkcore.h"
#include "dbc/core/optionals.h"

struct DBCVkAllocatorVtable {
    ErrorCode (*init)(DBCVkAllocator* self);
    void (*deinit)(DBCVkAllocator* self);

    ErrorCode (*allocateBuffer)(DBCVkAllocator* self, const DBCVkBufferAllocationInfo* info, DBCVkBuffer* bufferOut);
    ErrorCode (*reallocateBuffer)(DBCVkAllocator* self, const DBCVkBufferAllocationInfo* info, DBCVkBuffer* bufferInOut);
    void (*freeBuffer)(DBCVkAllocator* self, DBCVkBuffer* buffer);
    ErrorCode (*mapBuffer)(DBCVkAllocator* self, DBCVkBuffer* buffer, void** dataOut);
    void (*unmapBuffer)(DBCVkAllocator* self, DBCVkBuffer* buffer);

    ErrorCode (*allocateImage)(DBCVkAllocator* self, const DBCVkImageAllocationInfo* info, DBCVkImage* imageOut);
    void (*freeImage)(DBCVkAllocator* self, DBCVkImage* image);

    ErrorCode (*uploadBufferData)(DBCVkAllocator* self, DBCVkBuffer* buffer, const void* data, size_t size, size_t offset);
    ErrorCode (*uploadImageData)(DBCVkAllocator* self, DBCVkImage* image, const void* data, const VkExtent3D* extent, uint32_t mipLevel);
};

struct DBCVkAllocator {
    DBCVkSystem* parent;
    DBCVkAllocatorVtable vtable;
};

DBCOptPointer dbc_vkAllocatorVMA(DBCVkSystem* system);
DBCOptPointer dbc_vkAllocatorPassthrough(DBCVkSystem* system);
DBCOptPointer dbc_vkAllocatorFreelist(DBCVkSystem* system);
DBCOptPointer dbc_vkAllocatorArena(DBCVkSystem* system);

static inline ErrorCode dbc_vkAllocBuffer(DBCVkAllocator* self, const DBCVkBufferAllocationInfo* info, DBCVkBuffer* bufferOut) {
    DBC_ASSERT(info->bufferSize > 0, "Illegal buffer of size zero allocated");
    return self->vtable.allocateBuffer(self, info, bufferOut);
}

static inline ErrorCode dbc_vkReallocBuffer(DBCVkAllocator* self, const DBCVkBufferAllocationInfo* info, DBCVkBuffer* bufferInOut) {
    return self->vtable.reallocateBuffer(self, info, bufferInOut);
}

static inline void dbc_vkFreeBuffer(DBCVkAllocator* self, DBCVkBuffer* buffer) {
    self->vtable.freeBuffer(self, buffer);
}

static inline ErrorCode dbc_vkMapBuffer(DBCVkAllocator* self, DBCVkBuffer* buffer, void** dataOut) {
    return self->vtable.mapBuffer(self, buffer, dataOut);
}

static inline void dbc_vkUnmapBuffer(DBCVkAllocator* self, DBCVkBuffer* buffer) {
    self->vtable.unmapBuffer(self, buffer);
}

static ErrorCode dbc_vkAllocImage(DBCVkAllocator* self, const DBCVkImageAllocationInfo* info, DBCVkImage* imageOut) {
    return self->vtable.allocateImage(self, info, imageOut);
}

static inline void dbc_vkFreeImage(DBCVkAllocator* self, DBCVkImage* image) {
    self->vtable.freeImage(self, image);
}

#endif //DBC_VKALLOCATOR_H
