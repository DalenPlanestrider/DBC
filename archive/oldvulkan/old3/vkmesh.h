#ifndef DBC_VKMESH_H
#define DBC_VKMESH_H

#include "dbc/render/vulkan/vkcore.h"

typedef struct DBCVkMesh {
    DBCResourceHandle handle;

    DBCVkBuffer vertexBuffer, indexBuffer;
    size_t vertexCount, indexCount, vertexStride;
} DBCVkMesh;

ErrorCode dbc_vkMeshCreate(DBCVkSystem* system, const DBCMeshData* data, DBCVkMesh* mesh);
void dbc_vkMeshDestroy(DBCVkSystem* system, DBCVkMesh* mesh);


#endif //DBC_VKMESH_H
