#include "dbc/render/vulkan/vkmaterialubomanager.h"
#include "dbc/render/vulkan/vkallocator.h"

#if 0

static ErrorCode sync(VkMaterialUBOManager* self, VkRenderer* renderer, DBCOptWindow* window, uint32_t frameNumber, VkMaterial* material) {
    ErrorCode code;

    VkMaterialFrameUBO* frameUBO = &self->frameUBOs[frameNumber];
    if (frameUBO->generation == material->ubo.generation) {
        return ERR_SUCCESS;
    }

    VkWindowData* data = window->scope;

    if ((code = data->util.memToGPUBuffer(data, renderer, &frameUBO->buffer, material->ubo.data, material->ubo.size, 0))) {
        return code;
    }

    frameUBO->generation = material->ubo.generation;

    return ERR_SUCCESS;
}

static ErrorCode bind(VkMaterialUBOManager* self, uint32_t frameNumber, VkWindowData* window) {

    return ERR_NOT_IMPLEMENTED;
}

static void deinit(VkMaterialUBOManager* self, VkRenderer* renderer) {
    for (size_t i = 0; i < self->frameUBOCount; i++) {
        renderer->gpuAllocator->freeBuffer(renderer->gpuAllocator, &self->frameUBOs[i].buffer);
    }

    dbc_free(self->allocator, self->frameUBOs);
}

ErrorCode dbc_vkMaterialUBOManagerInit(VkRenderer* renderer, size_t frameCount, VkMaterialUBOManager* managerOut) {
    managerOut->allocator = renderer->alloc;
    managerOut->frameUBOs = (VkMaterialFrameUBO*)dbc_alloc(managerOut->allocator, (frameCount * sizeof(VkMaterialFrameUBO)));
    managerOut->frameUBOCount = frameCount;

    ErrorCode code;

    for (size_t i = 0; i < frameCount; i++) {
        VkBufferCreateInfo bufferInfo = {
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = sizeof(VkMaterialFrameUBO),
            .usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
            .flags = 0,
        };

        VkAllocCreateInfo info = {
            .flags = 0,
            .location = VK_MEMORY_LOCATION_DEVICE,
            .usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        };

        if ((code = renderer->gpuAllocator->allocBuffer(renderer->gpuAllocator, &info, &managerOut->frameUBOs[i].buffer)) != ERR_SUCCESS) {
            return code;
        }

        managerOut->frameUBOs[i].generation = 0;
    }

    managerOut->sync = sync;
    managerOut->bind = bind;
    managerOut->deinit = deinit;

    return ERR_SUCCESS;
}
#endif