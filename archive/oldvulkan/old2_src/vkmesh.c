#include "dbc/render/vulkan/vkmesh.h"
#include "dbc/render/vulkan/vkrenderer.h"
#include "dbc/render/vulkan/vkutilfuncs.h"

static void dbc_meshDeinit(VkMesh* mesh, VkRenderer* renderer) {
    renderer->gpuAllocator->freeBuffer(renderer->gpuAllocator, &mesh->vertexBuffer);
    renderer->gpuAllocator->freeBuffer(renderer->gpuAllocator, &mesh->indexBuffer);

    dbc_free(mesh->alloc, mesh);
}

ErrorCode dbc_vkMeshInit(VkRenderer* renderer, DBCOptWindow* window, const DBCMeshData* data, VkMesh** meshOut) {
    size_t indBytes = data->indexCount * sizeof(uint32_t);
    size_t vertBytes = data->vertexCount * dbc_vertexStride(&data->layout);

    ErrorCode code;

    VkMesh* mesh = dbc_alloc(renderer->alloc, sizeof(VkMesh));
    if (!mesh) { return ERR_ALLOC_FAIL; }

    mesh->alloc = renderer->alloc;


    VkAllocCreateInfo allocCreateInfo = {
        .location = VK_MEMORY_LOCATION_DEVICE,
        .buffer = {
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
            .size = vertBytes
        }
    };

    if ((code = renderer->gpuAllocator->allocBuffer(renderer->gpuAllocator, &allocCreateInfo, &mesh->vertexBuffer))) {
        goto fail;
    }

    allocCreateInfo = (VkAllocCreateInfo){
        .location = VK_MEMORY_LOCATION_DEVICE,
        .buffer = {
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
            .size = indBytes
        }
    };

    if ((code = renderer->gpuAllocator->allocBuffer(renderer->gpuAllocator, &allocCreateInfo, &mesh->indexBuffer))) {
        goto fail;
    }

    VkWindowData* windata = renderer->windowManager.windowData(&renderer->windowManager, window);
    if (!windata) {
        code = ERR_INVALID_STATE;
        goto fail;
    }

    //size_t required = MAX(vertBytes, indBytes);
    if ((code = windata->util.memToGPUBuffer(windata, renderer, &mesh->vertexBuffer, data->vertexData, vertBytes, 0))) {
        goto fail;
    }

    if ((code = windata->util.memToGPUBuffer(windata, renderer, &mesh->indexBuffer, data->indexData, indBytes, 0))) {
        goto fail;
    }

    mesh->indexCount = data->indexCount;
    mesh->vertexCount = data->vertexCount;
    mesh->deinit = dbc_meshDeinit;

    *meshOut = mesh;
    return ERR_SUCCESS;
fail:
    if (mesh) {
        renderer->gpuAllocator->freeBuffer(renderer->gpuAllocator, &mesh->vertexBuffer);
        renderer->gpuAllocator->freeBuffer(renderer->gpuAllocator, &mesh->indexBuffer);
        dbc_free(mesh->alloc, mesh);
    }

    return code;
}
