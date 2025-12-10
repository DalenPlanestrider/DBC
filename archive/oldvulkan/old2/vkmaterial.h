#ifndef DBC_VKMATERIAL_H
#define DBC_VKMATERIAL_H

#include "dbc/render/render.h"

struct VkRenderer;
typedef struct VkRenderer VkRenderer;

struct VkUBO;
typedef struct VkUBO VkUBO;

struct VkMaterial;
typedef struct VkMaterial VkMaterial;

struct VkUBO {
    void* data;
    size_t size;
    uint32_t set;
    uint32_t binding;
    uint32_t generation;
};

struct VkMaterial {
    DBCAllocator* alloc;

    ResourceHandle shader;
    ResourceHandle textures[DBC_MAX_MATERIAL_TEXTURES];
    size_t texCount;

    VkUBO ubo;

    ErrorCode (*setUniform)(VkMaterial* self, VkRenderer* renderer, strview name, void* data, size_t dataSize);
    void (*deinit)(VkMaterial* self, VkRenderer* renderer);
};

ErrorCode dbc_vkMaterialInit(VkRenderer* renderer, ResourceHandle shader, ResourceHandle* texes, size_t texcount, VkMaterial** matOut);

#endif //DBC_VKMATERIAL_H
