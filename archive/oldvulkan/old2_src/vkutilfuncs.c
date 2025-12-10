#include "dbc/render/vulkan/vkutilfuncs.h"
#include "dbc/render/vulkan/vkwindowmanager.h"
#include "dbc/render/vulkan/vkrenderer.h"

ErrorCode dbc_vkBufferTransfer(VkRenderer* renderer, DBCOptWindow* window, const VkBufferTransfer* transfer) {
    VkWindowData* data = (VkWindowData*)window->scope;

    VkCommandBufferBeginInfo beginInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
    };

    if (vkBeginCommandBuffer(data->windowState.transferCmdBuffer, &beginInfo) != VK_SUCCESS) {
        return ERR_LIBRARY_CALL_FAIL;
    }

    VkBufferCopy copyRegion = {
        .size = transfer->size,
        .srcOffset = transfer->srcOffset,
        .dstOffset = transfer->destOffset
    };

    vkCmdCopyBuffer(data->windowState.transferCmdBuffer, transfer->src, transfer->dest, 1, &copyRegion);
    vkEndCommandBuffer(data->windowState.transferCmdBuffer);

    VkSubmitInfo submitInfo = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .commandBufferCount = 1,
        .pCommandBuffers = &data->windowState.transferCmdBuffer
    };

    // TODO: at some point, make this a fence instead
    vkQueueSubmit(renderer->global.graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(renderer->global.graphicsQueue);

    return ERR_SUCCESS;
}
