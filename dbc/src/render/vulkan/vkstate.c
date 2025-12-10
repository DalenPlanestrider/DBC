#include "dbc/render/vulkan/vkstate.h"
#include "dbc/core/allocator.h"
#include "dbc/render/vulkan/vkextension.h"
#include "dbc/render/vulkan/vksystem.h"
#include "dbc/render/vulkan/vklog.h"
#include "dbc/render/vulkan/vkrendersource.h"
#include "dbc/render/vulkan/vkrendertarget.h"

ErrorCode dbc_vkStateCreate(DBCVkSystem* system, DBCVkState** stateOut) {
    DBCVkState* state = dbc_alloc(system->base.allocator, sizeof(DBCVkState));

    if (!state) {
        return ERR_ALLOC_FAIL;
    }

    memset(state, 0, sizeof(*state));

    state->system = system;


    *stateOut = state;
    return ERR_SUCCESS;
}

void dbc_vkStateDestroy(DBCVkState* state) {
    if (!state) { return; }

    dbc_free(state->system->base.allocator, state);
}

ErrorCode dbc_vkStateBeginFrame(DBCVkState* state, DBCVkRenderSource* source) {
    #if DBC_DEBUG
    if (state->currentSource != NULL) {
        VK_ERROR(state->system, "Can't begin a frame while in the middle of another frame!");
        return ERR_INVALID_STATE;
    }
    #endif

    ErrorCode code = ERR_SUCCESS;
    VkResult result;

    DBCVkFramebuffer* fb = dbc_vkSourceStartFrame(source);
    if (!fb) {
        VK_ERROR(state->system, "Failed to start frame!");
        return ERR_INVALID_STATE;
    }

    VkCommandBufferBeginInfo beginInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
    };

    if ((result = vkBeginCommandBuffer(fb->commandBuffer, &beginInfo))) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(state->system, "Failed to begin command buffer!");
        goto end;
    }

    if (dbc_vkExtIsDeviceExtensionSupported(state->system->extensions, VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME)) {
        if ((code = dbc_vkFramebufferTransitionFormat(fb, DBCVK_ATTACHMENT_ALL, DBCVK_FRAMEBUFFER_FORMAT_ATTACHMENT_OPTIMAL))) {
            VK_ERROR(state->system, "Failed to transition framebuffer format: {code}", code);
            goto end;
        }
    }
    else {
        VK_ERROR(state->system, "Usage of render passes not implemented!");
        return ERR_NOT_IMPLEMENTED;
    }

    VkViewport viewport = {
        .width = source->extent.width,
        .height = source->extent.height,
    };

    VkRect2D scissor = {
        .extent = source->extent
    };

    vkCmdSetViewport(fb->commandBuffer, 0, 1, &viewport);
    vkCmdSetScissor(fb->commandBuffer, 0, 1, &scissor);

    state->currentSource = source;
    state->frameState = DBCVK_FRAME_STATE_FRAME;
end:
    return code;
}

ErrorCode dbc_vkStateEndFrame(DBCVkState* state, DBCVkRenderSource* source) {
    #if DBC_DEBUG
    if (!state->currentSource) {
        VK_ERROR(state->system, "Can't end a frame while not in the middle of a frame!");
        return ERR_INVALID_STATE;
    }

    if (state->currentSource != source) {
        VK_ERROR(state->system, "Wrong source to end the frame of!");
        return ERR_INVALID_STATE;
    }

    if (state->frameState != DBCVK_FRAME_STATE_PASS && state->frameState != DBCVK_FRAME_STATE_FRAME) {
        VK_ERROR(state->system, "Can't end a frame while not in the middle of a frame!");
        return ERR_INVALID_STATE;
    }
    #endif

    ErrorCode code = ERR_SUCCESS;
    VkResult result;

    if (state->frameState == DBCVK_FRAME_STATE_PASS) {
        try(dbc_vkStateEndPass(state, source)) {
            goto end;
        }
    }

    DBCVkFramebuffer* fb = dbc_vkSourceCurrentFrame(source);

    if ((result = vkEndCommandBuffer(fb->commandBuffer))) {
        VK_ERROR(state->system, "Failed to end command buffer");
        code = dbc_vkErrToDBCErr(result);
        goto end;
    }

    VkSemaphore waitSemaphores[] = { source->available[source->curFrame] };
    VkSemaphore signalSemaphores[] = { source->finished[source->curFrame] };
    VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };

    VkSubmitInfo submitInfo = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .waitSemaphoreCount = arraylen(waitSemaphores),
        .pWaitSemaphores = waitSemaphores,
        .pWaitDstStageMask = waitStages,
        .commandBufferCount = 1,
        .pCommandBuffers = &fb->commandBuffer,
        .signalSemaphoreCount = arraylen(signalSemaphores),
        .pSignalSemaphores = signalSemaphores
    };

    if ((result = vkQueueSubmit(state->system->graphicsQueue, 1, &submitInfo, source->inFlight[source->curFrame]))) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(state->system, "Failed to submit draw queue: {vkresult} - {code}", result, code);
        goto end;
    }

    for (size_t i = 0; i < state->system->renderSourceCount; i++) {
        DBCVkRenderTarget* target = &state->system->renderTargets[i];

        if (target->source != source->id) {
            continue;
        }

        if (target->type == DBC_RENDERTARGET_TYPE_WINDOW) {
            VkPresentInfoKHR presentInfo = {
                .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
                .waitSemaphoreCount = arraylen(signalSemaphores),
                .pWaitSemaphores = signalSemaphores,
                .swapchainCount = 1,
                .pSwapchains = &source->swapchain,
                .pImageIndices = &source->fbIndex
            };

            vkQueuePresentKHR(state->system->presentQueue, &presentInfo);
        }
        else {
            VK_WARN(state->system, "Presentation to non-window targets not yet implemented");
        }
    }

    state->currentSource = NULL;
    state->frameState = DBCVK_FRAME_STATE_NONE;
end:
    return code;
}

ErrorCode dbc_vkStateBeginPass(DBCVkState* state, DBCVkRenderSource* source, uint32_t drawTo, uint32_t clear) {
    #if DBC_DEBUG
    if (!state->currentSource) {
        VK_ERROR(state->system, "Can't start a pass while not in a frame!");
        return ERR_INVALID_STATE;
    }

    if (state->currentSource != source) {
        VK_ERROR(state->system, "Wrong source to start a pass in!");
        return ERR_INVALID_STATE;
    }

    if (state->frameState != DBCVK_FRAME_STATE_FRAME) {
        VK_ERROR(state->system, "Can't start a pass while not in the middle of a frame!");
        return ERR_INVALID_STATE;
    }
    #endif

    DBCVkFramebuffer* fb = dbc_vkSourceCurrentFrame(source);

    if (dbc_vkExtIsDeviceExtensionSupported(state->system->extensions, VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME)) {
        DBC_ASSERT(source->attachmentFlags == DBCVK_ATTACHMENT_COLOR, "Dynamic rendering for non-color attachments not yet supported");

        VkRenderingAttachmentInfo infos[] = {
            {
                .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                .imageView = fb->views[DBCVK_ATTACHMENT_COLOR_INDEX],
                .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                .loadOp = (clear & DBC_ATTACHMENT_COLOR) ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD,
                .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
                .clearValue = { .color = {.float32 = { source->clearColor[0], source->clearColor[1], source->clearColor[2], source->clearColor[3] }}}
            },
            /*
            {
                .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                .imageView = fb->views[DBCVK_FRAMEBUFFER_DEPTH_INDEX],
                .imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                .loadOp = (cmd->clear & DBC_WINATTACHMENT_DEPTH) ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD,
                .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
                .clearValue = { .depthStencil = { 1.0f, 0} }
            },
            {
                .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                .imageView = fb->views[VK_FRAMEBUFFER_STENCIL_INDEX],
                .imageLayout = VK_IMAGE_LAYOUT_STENCIL_ATTACHMENT_OPTIMAL,
                .loadOp = (cmd->clear & DBC_WINATTACHMENT_STENCIL) ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD,
                .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
                .clearValue = { .depthStencil = { 1.0f, 0} }
            }
            */
        };

        VkRenderingInfo renderingInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
            .renderArea = {
                .offset = {0, 0},
                .extent = source->extent
            },
            .layerCount = 1,
            .colorAttachmentCount = (drawTo & DBC_ATTACHMENT_COLOR) ? 1 : 0,
            .pColorAttachments = (drawTo & DBC_ATTACHMENT_COLOR) ? &infos[0] : NULL,
            //.pDepthAttachment = (cmd->drawTo & DBC_WINATTACHMENT_DEPTH) ? &infos[1] : NULL,
            //.pStencilAttachment = (cmd->drawTo & DBC_WINATTACHMENT_STENCIL) ? &infos[2] : NULL
        };

        vkCmdBeginRenderingKHR(fb->commandBuffer, &renderingInfo);
    }
    else {
        VK_ERROR(state->system, "Non-dynamic rendering not yet supported");
        return ERR_NOT_IMPLEMENTED;
    }

    state->frameState = DBCVK_FRAME_STATE_PASS;
    return ERR_SUCCESS;
}

ErrorCode dbc_vkStateEndPass(DBCVkState* state, DBCVkRenderSource* source) {
    #if DBC_DEBUG
    if (!state->currentSource) {
        VK_ERROR(state->system, "Can't end a pass while not in a pass!");
        return ERR_INVALID_STATE;
    }

    if (state->currentSource != source) {
        VK_ERROR(state->system, "Wrong source to end a pass in!");
        return ERR_INVALID_STATE;
    }

    if (state->frameState != DBCVK_FRAME_STATE_PASS) {
        VK_ERROR(state->system, "Can't end a pass while not in the middle of a pass!");
        return ERR_INVALID_STATE;
    }
    #endif

    DBCVkFramebuffer* fb = dbc_vkSourceCurrentFrame(source);

    if (dbc_vkExtIsDeviceExtensionSupported(state->system->extensions, VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME)) {
        vkCmdEndRendering(fb->commandBuffer);
    }
    else {
        VK_ERROR(state->system, "Non-dynamic render not yet supported");
    }

    state->frameState = DBCVK_FRAME_STATE_FRAME;
    return ERR_SUCCESS;
}

ErrorCode dbc_vkStateBindMaterial(DBCVkState* state, DBCResource material) {
    return ERR_NOT_IMPLEMENTED;
}
