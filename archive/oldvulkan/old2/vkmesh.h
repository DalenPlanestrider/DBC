#ifndef DBC_VKMESH_H
#define DBC_VKMESH_H

#include "dbc/render/vulkan/vkallocator.h"
#include "dbc/core/allocator.h"
#include "dbc/render/render.h"

struct DBCOptWindow;
typedef struct DBCOptWindow DBCOptWindow;

struct VkMesh;
typedef struct VkMesh VkMesh;

struct VkMesh {
    DBCAllocator* alloc;

    VkAllocBuffer vertexBuffer;
    VkAllocBuffer indexBuffer;
    size_t indexCount;
    size_t vertexCount;

    void (*deinit)(VkMesh* self, VkRenderer* renderer);
};


ErrorCode dbc_vkMeshInit(VkRenderer* renderer, DBCOptWindow* window, const DBCMeshData* meshData, VkMesh** meshOut);

#endif //DBC_VKMESH_H
