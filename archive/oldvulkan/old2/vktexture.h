#ifndef DBC_VKTEXTURE_H
#define DBC_VKTEXTURE_H

#include "dbc/render/vulkan/vkallocator.h"
#include "dbc/core/allocator.h"
#include "dbc/render/render.h"
#include "dbc/render/vulkan/vkwindow.h"

struct VkTexture;
typedef struct VkTexture VkTexture;

struct VkTexture {
    DBCAllocator* alloc;

    VkAllocImage image;
    VkImageView view;

    void (*deinit)(VkTexture* self);
};


ErrorCode dbc_vkTextureInit(DBCAllocator* alloc, VkRenderer* renderer, VkWindowData* data, const DBCImageData* imageData, VkTexture** texOut);


#endif //DBC_VKTEXTURE_H
