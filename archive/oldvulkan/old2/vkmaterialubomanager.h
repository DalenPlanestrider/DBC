#ifndef DBC_VKMATERIALUBOMANAGER_H
#define DBC_VKMATERIALUBOMANAGER_H

#include "dbc/render/vulkan/vkrenderer.h"
#include "dbc/render/vulkan/vkallocator.h"
#include "dbc/render/vulkan/vkmaterial.h"

#if 0
typedef struct VkMaterialFrameUBO {
    VkAllocBuffer buffer;
    uint32_t generation;
    // Some sorta descriptor set or something
} VkMaterialFrameUBO;

struct VkMaterialUBOManager;
typedef struct VkMaterialUBOManager VkMaterialUBOManager;

struct VkMaterialUBOManager {
    DBCAllocator* allocator;
    VkMaterialFrameUBO* frameUBOs;
    size_t frameUBOCount;

    ErrorCode (*sync)(VkMaterialUBOManager* self, VkRenderer* render, DBCOptWindow* window, uint32_t frameNumber, VkMaterial* material);
    ErrorCode (*bind)(VkMaterialUBOManager* self, uint32_t frameNumber, VkWindowData* window);
    void (*deinit)(VkMaterialUBOManager* self, VkRenderer* renderer);
};

ErrorCode dbc_vkMaterialUBOManagerInit(VkRenderer* renderer, size_t frameCount, VkMaterialUBOManager* managerOut);
#endif


#endif //DBC_VKMATERIALUBOMANAGER_H
