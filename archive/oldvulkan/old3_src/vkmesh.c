#include "dbc/render/vulkan/vkmesh.h"
#include "dbc/render/vulkan/vksystem.h"

ErrorCode dbc_vkMeshCreate(DBCVkSystem* system, const DBCMeshData* data, DBCVkMesh* mesh) {
    ErrorCode code = ERR_SUCCESS;


    DBCVkMesh newMesh = {
        .vertexCount = data->vertexCount,
        .indexCount = data->indexCount,
        .vertexStride = dbc_vertexStride(&data->layout)
    };

    size_t vertexSize = newMesh.vertexStride * data->vertexCount;

    DBCVkAllocationInfo vAllocationInfo = {
        .bufferSize = vertexSize,
        .bufferUsage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        .memoryLocation = DBCVK_MEMORY_LOCATION_DEVICE
    };

    if ((code = dbc_vkAllocBuffer(system->gpuAllocator, &vAllocationInfo, &newMesh.vertexBuffer))) {
        goto end;
    }

    size_t indexSize = sizeof(uint32_t) * data->indexCount;

    DBCVkAllocationInfo iAllocationInfo = {
        .bufferSize = indexSize,
        .bufferUsage = VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        .memoryLocation = DBCVK_MEMORY_LOCATION_DEVICE
    };

    if ((code = dbc_vkAllocBuffer(system->gpuAllocator, &iAllocationInfo, &newMesh.indexBuffer))) {
        goto end;
    }

    size_t maxSize = MAX(vertexSize, indexSize);

    if (system->transferBuffer.allocation.size < maxSize) {
        if ((code = dbc_vkResizeTransferBuffer(system, maxSize))) {
            goto end;
        }
    }

    if ((code = dbc_vkUploadBufferData(system->gpuAllocator, &system->transferBuffer, data->vertexData, vertexSize, 0))) {
        goto end;
    }

    DBCVkBufferTransfer transfer = {
        .source = &system->transferBuffer,
        .dst = &newMesh.vertexBuffer,
        .size = vertexSize
    };

    if ((code = dbc_vkBufferTransfer(system, &transfer))) {
        goto end;
    }

    if ((code = dbc_vkUploadBufferData(system->gpuAllocator, &system->transferBuffer, data->indexData, indexSize, 0))) {
        goto end;
    }

    transfer = (DBCVkBufferTransfer){
        .source = &system->transferBuffer,
        .dst = &newMesh.indexBuffer,
        .size = indexSize
    };

    if ((code = dbc_vkBufferTransfer(system, &transfer))) {
        goto end;
    }

end:
    if (!code) {
        *mesh = newMesh;
    }
    else {
        dbc_vkFreeBuffer(system->gpuAllocator, &newMesh.vertexBuffer);
        dbc_vkFreeBuffer(system->gpuAllocator, &newMesh.indexBuffer);
    }

    return code;
}

void dbc_vkMeshDestroy(DBCVkSystem* system, DBCVkMesh* mesh) {
    dbc_vkFreeBuffer(system->gpuAllocator, &mesh->vertexBuffer);
    dbc_vkFreeBuffer(system->gpuAllocator, &mesh->indexBuffer);
}