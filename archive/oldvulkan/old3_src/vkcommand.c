#include "dbc/render/vulkan/vkcommand.h"

#include <stdlib.h>

#include "dbc/render/vulkan/vksystem.h"
#include "dbc/render/vulkan/vksource.h"
#include "dbc/render/vulkan/vkasset.h"
#include "dbc/format/glsl.h"
#include "dbc/system/font.h"




static ErrorCode cmdFetchWindowRenderSource(DBCVkSystem* self, DBCCmdFetchWindowRenderSource* cmd) {
    for(size_t i = 0; i < self->renderTargetCount; i++) {
        DBCVkRenderTarget* tgt = &self->renderTargets[i];
        if (tgt->type == DBC_RENDERTARGET_TYPE_WINDOW && tgt->as.window == cmd->window) {
            cmd->renderSource = (DBCRenderSource*)&self->renderSources[self->renderTargets[i].sourceID];
            return ERR_SUCCESS;
        }
    }

    return ERR_NO_MATCH;
}

static ErrorCode cmdFrameBegin(DBCVkSystem* self, DBCRenderSource* s) {
    DBCVkRenderSource* src = (DBCVkRenderSource*)s;

    VkResult result;
    ErrorCode code;

    if ((code = dbc_vkStateBeginFrame(self, &self->state, src))) {
        return code;
    }

    DBCVkFramebuffer* framebuffer = dbc_vkSourceStartFrame(src);

    vkResetCommandBuffer(framebuffer->commandBuffer, 0);

    VkCommandBufferBeginInfo beginInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
    };


    if ((result = vkBeginCommandBuffer(framebuffer->commandBuffer, &beginInfo))) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(self->vklog, "Failed to begin command buffer: {vkresult} {code}", result, code);
        return code;
    }

    if (DBC_VK_OPTEXT_DYNAMIC_RENDERING(self)) {
        if ((code = dbc_vkFramebufferTransitionFormat(framebuffer, DBCVK_ATTACHMENT_ALL, DBCVK_FRAMEBUFFER_FORMAT_ATTACHMENT_OPTIMAL))) {
            VK_ERROR(self->vklog, "Failed to transition framebuffer format: {code}", code);
            return code;
        }
    }
    else {
        DBC_ASSERT(false, "Non-dynamic rendering not yet supported");
    }

    VkViewport viewport = {
        .width = src->extent.width,
        .height = src->extent.height
    };

    vkCmdSetViewport(framebuffer->commandBuffer, 0, 1, &viewport);

    VkRect2D scissor = {
        .extent = src->extent
    };

    vkCmdSetScissor(framebuffer->commandBuffer, 0, 1, &scissor);


    self->deletionQueue.frameNo++;
    return ERR_SUCCESS;
}

static ErrorCode cmdRenderPassBegin(DBCVkSystem* self, DBCRenderSource* s, DBCCmdRenderPassBegin* cmd) {
    ErrorCode code;

    DBCVkRenderSource* src = (DBCVkRenderSource*)s;
    DBCVkFramebuffer* fb = dbc_vkSourceCurrentFrame(src);

    if ((code = dbc_vkStateBeginPass(self, &self->state, src, cmd->drawTo))) {
        return code;
    }

    if (DBC_VK_OPTEXT_DYNAMIC_RENDERING(self)) {
        DBC_ASSERT(INRANGE(src->windowID, 0, self->windowStateCount - 1), "Invalid window state");
        DBCVkWindowState* windowState = &self->windowStates[src->windowID];

        DBC_ASSERT(src->attachmentFlags == DBC_ATTACHMENT_COLOR, "Dynamic rendering for non-color attachments not yet supported");

        VkRenderingAttachmentInfo infos[] = {
            {
                .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                .imageView = fb->views[DBCVK_ATTACHMENT_COLOR_INDEX],
                .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                .loadOp = (cmd->clear & DBC_ATTACHMENT_COLOR) ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD,
                .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
                .clearValue = { .color = {.float32 = { windowState->clearColor[0], windowState->clearColor[1], windowState->clearColor[2], windowState->clearColor[3] }}}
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
                .extent = windowState->swapExtent
            },
            .layerCount = 1,
            .colorAttachmentCount = (cmd->drawTo & DBC_ATTACHMENT_COLOR) ? 1 : 0,
            .pColorAttachments = (cmd->drawTo & DBC_ATTACHMENT_COLOR) ? &infos[0] : NULL,
            //.pDepthAttachment = (cmd->drawTo & DBC_WINATTACHMENT_DEPTH) ? &infos[1] : NULL,
            //.pStencilAttachment = (cmd->drawTo & DBC_WINATTACHMENT_STENCIL) ? &infos[2] : NULL
        };

        vkCmdBeginRenderingKHR(fb->commandBuffer, &renderingInfo);
    }
    else {
        DBC_ASSERT(false, "Non-dynamic rendering not yet implemented");
    }

    return ERR_SUCCESS;
}

static ErrorCode cmdRenderPassEnd(DBCVkSystem* self, DBCRenderSource* s) {
    ErrorCode code;

    DBCVkRenderSource* src = (DBCVkRenderSource*)s;
    DBCVkFramebuffer* fb = dbc_vkSourceCurrentFrame(src);

    if ((code = dbc_vkStateEndPass(self, &self->state, src))) {
        return code;
    }

    if (DBC_VK_OPTEXT_DYNAMIC_RENDERING(self)) {
        vkCmdEndRendering(fb->commandBuffer);
    }
    else {
        DBC_ASSERT(false, "Non-dynamic rendering not yet implemented");
    }

    return ERR_SUCCESS;
}

static ErrorCode cmdFrameEnd(DBCVkSystem* self, DBCRenderSource* s) {
    ErrorCode code;
    VkResult result;

    DBCVkRenderSource* src = (DBCVkRenderSource*)s;
    DBCVkFramebuffer* fb = dbc_vkSourceCurrentFrame(src);

    if ((code = dbc_vkStateEndFrame(self, &self->state))) {
        return code;
    }

    if (DBC_VK_OPTEXT_DYNAMIC_RENDERING(self)) {
        if ((code = dbc_vkFramebufferTransitionFormat(fb, DBC_ATTACHMENT_COLOR, DBCVK_FRAMEBUFFER_FORMAT_PRESENT))) {
            VK_ERROR(self->vklog, "Failed to transition image layout for presentation");
            return code;
        }
    }

    if ((result = vkEndCommandBuffer(fb->commandBuffer))) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(self->vklog, "Failed to end command buffer: {vkresult} {code}", result, code);
        return code;
    }

    VkSemaphore waitSemaphores[] = { src->available[src->curFrame] };
    VkSemaphore signalSemaphores[] = { src->finished[src->curFrame] };
    VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };

    VkSubmitInfo submitInfo = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = waitSemaphores,
        .pWaitDstStageMask = waitStages,
        .commandBufferCount = 1,
        .pCommandBuffers = &fb->commandBuffer,
        .signalSemaphoreCount = 1,
        .pSignalSemaphores = signalSemaphores
    };

    if ((result = vkQueueSubmit(self->graphicsQueue, 1, &submitInfo, src->inFlight[src->curFrame])) != VK_SUCCESS) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(self->vklog, "Failed to submit draw queue: {vkresult} {code}", result, code);
        return code;
    }

    for(size_t i = 0; i < self->renderTargetCount; i++) {
        DBCVkRenderTarget* target = &self->renderTargets[i];

        if (target->sourceID != src->id) {
            continue;
        }

        if (target->type == DBC_RENDERTARGET_TYPE_WINDOW) {
            VkPresentInfoKHR presentInfo = {
                .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
                .waitSemaphoreCount = 1,
                .pWaitSemaphores = signalSemaphores,
                .swapchainCount = 1,
                .pSwapchains = &src->swapchain,
                .pImageIndices = &src->fbIndex
            };

            vkQueuePresentKHR(self->presentQueue, &presentInfo);
        }
        else {
            DBC_ASSERT(false, "Presentation to non-window targets not yet implemented");
        }
    }

    dbc_vkSourceEndFrame(src);
    dbc_vkQueueProcess(self);

    return ERR_SUCCESS;
}

static ErrorCode cmdShaderCreate(DBCVkSystem* self, DBCCmdShaderCreate* cmd) {
    ErrorCode code = ERR_SUCCESS;

    bool containsSource = false;

    for (size_t i = 0; i < DBC_MAX_SHADER_STAGES; i++) {
        const DBCShaderStage* stage = &cmd->data.stages[i];

        if (stage->type == DBC_SHADER_STAGE_NONE) { break; }

        if (stage->language == DBC_SHADER_LANG_SPV) {
            if (!stage->as.binary.data || stage->as.binary.len == 0 || stage->as.binary.len % 4 != 0) {
                return ERR_COMMAND_INVALID;
            }
        }
        else {
            containsSource = true;

            if (dbc_strviewEmpty(stage->as.text)) {
                return ERR_COMMAND_INVALID;
            }
        }
    }

    DBCVkShader baseShader = {0};


    try(dbc_vkShaderCreate(self, cmd, &baseShader)) {
        goto end;
    }

    DBCResourceHandle handle = dbc_resourceSetType(self->nextHandle++, DBC_RESOURCE_TYPE_SHADER);
    try(dbc_vkResourceCreate(self, handle, &baseShader)) {
        goto end;
    }

end:
    if (code) {
        dbc_vkShaderDestroy(self, &baseShader);
        cmd->handleOut = DBC_INVALID_RESOURCE;
    }
    else {
        cmd->handleOut = handle;
    }

    return code;
}

static ErrorCode cmdMaterialCreate(DBCVkSystem* self, DBCCmdMaterialCreate* cmd) {
    ErrorCode code = ERR_SUCCESS;

    DBCVkMaterial newMat = {0};
    DBCVkMaterialData materialData = {
        .shader = cmd->shader,
        .textureCount = cmd->textureCount
    };

    DBCRenderExtension* ext = cmd->extension;
    while (ext) {
        if (ext->type == DBC_RENDEXT_ASSET_TAG) {
            DBCRenderExtAssetTag* tag = (DBCRenderExtAssetTag*)ext;
            materialData.tag = tag->tag;
        }

        ext = ext->next;
    }

    memcpy(&materialData.textures, cmd->textures, sizeof(materialData.textures));

    try(dbc_vkMaterialCreate(self, &materialData, &newMat)) {
        VK_ERROR(self->vklog, "Failed to create material: {char*} - {code}", newMat.assetTag, code);
        goto end;
    }

    DBCResourceHandle handle = dbc_resourceSetType(self->nextHandle++, DBC_RESOURCE_TYPE_MATERIAL);
    try(dbc_vkResourceCreate(self, handle, &newMat)) {
        VK_ERROR(self->vklog, "Failed to store material: {char*} - {code}", newMat.assetTag, code);
        goto end;
    }

end:
    cmd->handleOut = code ? DBC_INVALID_RESOURCE : handle;
    return code;
}

static ErrorCode cmdUniformSet(DBCVkSystem* self, DBCCmdUniformSet* cmd) {
    if (cmd->uniformName.len == 0 || cmd->dataLen == 0 || !cmd->data) { return ERR_ILLEGAL_PARAMS; }

    DBCVkMaterial* material = dbc_vkResourceGet(self, cmd->material);
    if (!material) { return ERR_NO_MATERIAL; }

    DBCVkShader* shader = dbc_vkResourceGet(self, material->shader);
    if (!shader) { return ERR_NO_SHADER; }


    DBCVkShaderLocation* set = &shader->descriptorSets[DBCVK_SHADER_MATERIAL_SET_INDEX];
    if (set->stages == 0) { return ERR_INVALID_STATE; }
    if (set->childCount == 0) { return ERR_LOGIC_TRAP; }

    DBCVkShaderLocation* loc = set;

    strbuf component = dbc_strbufStack(4096);
    strview path = cmd->uniformName;
    while(path.len > 0) {
        dbc_strbufClear(&component);
        dbc_strviewShiftUntil(&path, &component, ".");
        dbc_strviewPopChar(&path);

        bool found = false;

        for(size_t i = 0; i < loc->childCount; i++) {
            DBCVkShaderLocation* child = &loc->children[i];

            if (dbc_strequalCToStrbuf(child->name, &component)) {
                loc = child;
                found = true;
                break;
            }
        }

        if (!found) {
            VK_ERROR(self->vklog, "Unable to locate component {strbuf*} in path {strview*}", &component, &cmd->uniformName);
            return ERR_NO_MATCH;
        }
    }

    if (cmd->dataLen != loc->size) {
        VK_ERROR(self->vklog, "Type sizes don't match, aborting for safety");
        return ERR_INVALID_STATE;
    }

    uint8_t* buffer = material->materialUBOBuffer;
    uint8_t* target = buffer + loc->offset;

    DBC_ASSERT(target + cmd->dataLen <= buffer + material->materialUBOSize, "Ran off the end of the UBO buffer");

    memcpy(target, cmd->data, cmd->dataLen);

    material->materialUBOGeneration++;

    return ERR_SUCCESS;
}

static ErrorCode cmdMeshCreate(DBCVkSystem* self, DBCCmdMeshCreate* cmd) {
    if (cmd->data.vertexCount == 0 || cmd->data.indexCount == 0) { return ERR_ILLEGAL_PARAMS; }

    ErrorCode code;

    DBCVkMesh newMesh = {0};
    try(dbc_vkMeshCreate(self, &cmd->data, &newMesh)) {
        goto end;
    }

    DBCResourceHandle handle = dbc_resourceSetType(self->nextHandle++, DBC_RESOURCE_TYPE_MESH);
    try(dbc_vkResourceCreate(self, handle, &newMesh)) {
        goto end;
    }
end:
    cmd->handleOut = code ? DBC_INVALID_RESOURCE : handle;
    return code;
}

static ErrorCode cmdMeshDrawTransform(DBCVkSystem* self, DBCVkRenderSource* source, DBCCmdMeshDrawTransform* cmd) {
    ErrorCode code;

    DBC_SCRATCH_PUSH();

    try(dbc_vkStateBindMaterial(self, &self->state, source, cmd->material)) {
        goto end;
    }

    DBCVkMaterial* mat = dbc_vkResourceGet(self, cmd->material);
    if (!mat) {
        code = ERR_NO_MATERIAL;
        goto end;
    }

    DBCVkShader* shader = dbc_vkResourceGet(self, mat->shader);
    if (!shader) {
        code = ERR_NO_SHADER;
        goto end;
    }

    if (shader->requirements & DBCVK_SHADER_REQUIREMENTS_PUSH) {
        uint8_t* pushBase = dbc_alloc(dbc_scratchAllocator(), shader->pushBlockSize);
        uint8_t* pushBlock = pushBase;

        for(size_t i = 0; i < DBCVK_SHADER_PUSH_FLAG_COUNT; i++) {
            if (shader->pushInterface & (1u << i)) {
                switch(1u << i) {
                    case DBCVK_SHADER_PUSH_INTERFACE_MESH: {
                        memcpy(pushBlock, cmd->transform, sizeof(mat4));
                        pushBase += sizeof(mat4);
                        break;
                    }
                    case DBCVK_SHADER_PUSH_INTERFACE_TRANSFORM: {
                        mat4 mvp;
                        dbc_mat4Mul(mvp, self->state.passData.view, self->state.passData.projection);
                        dbc_mat4Mul(mvp, mvp, cmd->transform);

                        memcpy(pushBlock, mvp, sizeof(mat4));
                        pushBase += sizeof(mat4);
                        break;
                    }
                    default:
                        VK_ERROR(self->vklog, "Shader uses push flag {char*}, but unable to supply it", dbc_vkShaderPushInterfaceFlagName(1u << i));
                        code = ERR_PUSH_DATA_MISMATCH;
                        goto end;
                }
            }
        }

        vkCmdPushConstants(
            dbc_vkSourceCurrentFrame(source)->commandBuffer,
            shader->layout,
            VK_SHADER_STAGE_ALL,
            0,
            shader->pushBlockSize,
            pushBase
        );

    }

    DBCVkFramebuffer* fb = dbc_vkSourceCurrentFrame(source);

    if (shader->requirements & DBCVK_SHADER_REQUIREMENTS_MESH) {
        try(dbc_vkStateBindMesh(self, &self->state, source, cmd->mesh)) {
            goto end;
        }

        DBCVkMesh* mesh = dbc_vkResourceGet(self, cmd->mesh);
        if (!mesh) {
            code = ERR_NO_MESH;
            goto end;
        }

        vkCmdDrawIndexed(fb->commandBuffer, mesh->indexCount, 1, 0, 0, 0);
    }
    else {
        DBC_ASSERT(false, "Figure out what to do with this case of a pure shader")
    }

end:
    return code;
}

static ErrorCode cmdDrawSquare(DBCVkSystem* self, DBCVkRenderSource* src, DBCCmdDrawSquare* cmd) {
    ErrorCode code;
    DBC_SCRATCH_PUSH();

    DBCResourceHandle squareMat = self->assets.internalMaterials[DBCVK_INTERNALMAT_SQUARE];

    try(dbc_vkStateBindMaterial(self, &self->state, src, squareMat)) {
        goto end;
    }

    DBCVkFramebuffer* fb = dbc_vkSourceCurrentFrame(src);

    DBCVkMaterial* mat = dbc_vkResourceGet(self, squareMat);
    if (!mat) {
        code = ERR_NO_MATERIAL;
        goto end;
    }

    DBCVkShader* shader = dbc_vkResourceGet(self, mat->shader);
    if (!shader) {
        code = ERR_NO_SHADER;
        goto end;
    }

    if (shader->requirements & DBCVK_SHADER_REQUIREMENTS_PUSH) {
        uint8_t* pushBase = dbc_alloc(dbc_scratchAllocator(), shader->pushBlockSize);
        uint8_t* pushBlock = pushBase;

        for(size_t i = 0; i < DBCVK_SHADER_PUSH_FLAG_COUNT; i++) {
            if (shader->pushInterface & (1u << i)) {
                switch(1u << i) {
                    case DBCVK_SHADER_PUSH_INTERFACE_EXTENT_SCREEN: {
                        vec4 ext = { cmd->x, cmd->y, cmd->w, cmd->h };
                        memcpy(pushBlock, ext, sizeof(vec4));
                        pushBlock += sizeof(vec4);
                        break;
                    }
                    case DBCVK_SHADER_PUSH_INTERFACE_COLOR: {
                        vec4 color = { cmd->color.r, cmd->color.g, cmd->color.b, cmd->color.a };
                        memcpy(pushBlock, color, sizeof(vec4));
                        pushBlock += sizeof(vec4);
                        break;
                    }
                    default:
                        VK_ERROR(self->vklog, "Shader uses push flag {char*}, but unable to supply it", dbc_vkShaderPushInterfaceFlagName(1u << i));
                        code = ERR_PUSH_DATA_MISMATCH;
                        goto end;
                }
            }
        }

        vkCmdPushConstants(
            fb->commandBuffer,
            shader->layout,
            VK_SHADER_STAGE_ALL,
            0,
            shader->pushBlockSize,
            pushBase
        );
    }

    if (shader->requirements & DBCVK_SHADER_REQUIREMENTS_MESH) {
        DBC_ASSERT(false, "The internal square shader should not require a mesh");
    }
    else {
        vkCmdDraw(fb->commandBuffer, 4, 1, 0, 0);
    }

end:
    DBC_SCRATCH_POP();
    return code;
}

static ErrorCode cmdCreateTexture(DBCVkSystem* self, DBCCmdTextureCreate* cmd) {
    ErrorCode code;

    DBCVkTextureCreateInfo textureCreateInfo = {
        .imageData = cmd->data
    };

    DBCVkTexture newTex = {0};
    try(dbc_vkTextureCreate(self, &textureCreateInfo, &newTex)) {
        cmd->handleOut = DBC_INVALID_RESOURCE;
        return code;
    }

    DBCResourceHandle handle = dbc_resourceSetType(self->nextHandle++, DBC_RESOURCE_TYPE_TEXTURE);
    try(dbc_vkResourceCreate(self, handle, &newTex)) {
        cmd->handleOut = DBC_INVALID_RESOURCE;
        return code;
    }

    cmd->handleOut = handle;
    return ERR_SUCCESS;
}

static ErrorCode cmdSetProjection(DBCVkSystem* self, DBCCmdSetProjection* cmd) {
    mat4 corrected;
    dbc_mat4Dup(corrected, cmd->transform);

    switch(cmd->projectionType) {
        default:
        case DBC_RENDER_PROJECTION_NONE:
            VK_ERROR(self->vklog, "Received a projection matrix of unknown or none type, don't know how to correct it");
            return ERR_ILLEGAL_PARAMS;
        case DBC_RENDER_PROJECTION_ORTHO:
        case DBC_RENDER_PROJECTION_PERSPECTIVE:
            dbc_mat4VulkanDepthCorrection(corrected);
            break;
        case DBC_RENDER_PROJECTION_CUSTOM:
            /* no op */
            break;
    }

    return dbc_vkStateUpdateProjection(self, &self->state, corrected);
}

static ErrorCode cmdSetView(DBCVkSystem* self, DBCCmdSetView* cmd) {
    return dbc_vkStateUpdateView(self, &self->state, cmd->transform);
}

static ErrorCode cmdDrawCube(DBCVkSystem* self, DBCVkRenderSource* src, DBCCmdDrawCube* cmd) {
    ErrorCode code;
    DBC_SCRATCH_PUSH();

    DBCResourceHandle cubeMat = self->assets.internalMaterials[DBCVK_INTERNALMAT_CUBE];

    try(dbc_vkStateBindMaterial(self, &self->state, src, cubeMat)) {
        goto end;
    }

    DBCVkFramebuffer* fb = dbc_vkSourceCurrentFrame(src);

    DBCVkMaterial* mat = dbc_vkResourceGet(self, cubeMat);
    if (!mat) {
        code = ERR_NO_MATERIAL;
        goto end;
    }

    DBCVkShader* shader = dbc_vkResourceGet(self, mat->shader);
    if (!shader) {
        code = ERR_NO_SHADER;
        goto end;
    }

    if (shader->requirements & DBCVK_SHADER_REQUIREMENTS_PUSH) {
        uint8_t* pushBase = dbc_alloc(dbc_scratchAllocator(), shader->pushBlockSize);
        uint8_t* pushBlock = pushBase;

        for(size_t i = 0; i < DBCVK_SHADER_PUSH_FLAG_COUNT; i++) {
            if (shader->pushInterface & (1u << i)) {
                switch(1u << i) {
                    case DBCVK_SHADER_PUSH_INTERFACE_MESH: {
                        float* fptr = (float*)pushBlock;
                        memcpy(fptr, cmd->transform, sizeof(mat4));
                        pushBlock += sizeof(mat4);
                        break;
                    }
                    case DBCVK_SHADER_PUSH_INTERFACE_TRANSFORM: {
                        float* fptr = (float*)pushBlock;

                        mat4 vp;
                        mat4 transform;
                        dbc_mat4Mul(vp, self->state.passData.projection, self->state.passData.view);
                        dbc_mat4Mul(transform, vp, cmd->transform);

                        memcpy(fptr, transform, sizeof(mat4));
                        pushBlock += sizeof(mat4);
                        break;
                    }
                    case DBCVK_SHADER_PUSH_INTERFACE_COLOR: {
                        float* fptr = (float*)pushBlock;
                        vec4 color = { cmd->color.r, cmd->color.g, cmd->color.b, cmd->color.a };

                        memcpy(fptr, color, sizeof(vec4));
                        pushBlock += sizeof(vec4);
                        break;
                    }
                    default:
                        VK_ERROR(self->vklog, "Shader uses push flag {char*}, but unable to supply it", dbc_vkShaderPushInterfaceFlagName(1u << i));
                        code = ERR_PUSH_DATA_MISMATCH;
                        goto end;
                }
            }
        }

        vkCmdPushConstants(
            fb->commandBuffer,
            shader->layout,
            VK_SHADER_STAGE_ALL,
            0,
            shader->pushBlockSize,
            pushBase
        );
    }

    if (shader->requirements & DBCVK_SHADER_REQUIREMENTS_MESH) {
        DBC_ASSERT(false, "The internal cube shader should not require a mesh");
    }
    else {
        vkCmdDraw(fb->commandBuffer, 36, 1, 0, 0);
    }


end:
    DBC_SCRATCH_POP();

    return code;
}

static ErrorCode cmdCreateFontFile(DBCVkSystem* self, DBCCmdCreateFontFile* cmd) {
    ErrorCode code = ERR_SUCCESS;
    VkResult result;
    DBCFont* font = NULL;

    DBCFontContext fctx = {
        .allocator = self->base.allocator,
        .maxAtlasWidth = self->physicalDeviceInfo.properties.limits.maxImageDimension2D,
        .maxAtlasHeight = self->physicalDeviceInfo.properties.limits.maxImageDimension2D,
    };

    DBCOptFont ofont = dbc_fontLoad(cmd->path, &fctx);
    if (!ofont.valid) {
        code = ofont.code;
        VK_ERROR(self->vklog, "Failed to create font: {code}", code);
        goto end;
    }

    font = ofont.font;

    try(dbc_fontRasterize(font, NULL)) {
        goto end;
    }

    DBCVkTextureCreateInfo textureCreateInfo = {
        .imageData = {
            .data = font->rasterData->data,
            .width = font->rasterData->width,
            .height = font->rasterData->height,
            .channels = font->rasterData->channels,
            .dimension = 2
        }
    };

    DBCVkFont newFont = {
        .font = font,
    };

    try(dbc_vkFontCreate(self, &newFont, &textureCreateInfo)) {
        VK_ERROR(self->vklog, "Failed to create font from image data: {code}", code);
        goto end;
    }

    dbc_fontDestroyRasterTexture(font);


    DBCResourceHandle handle = dbc_resourceSetType(self->nextHandle++, DBC_RESOURCE_TYPE_FONT);
    try(dbc_vkResourceCreate(self, handle, &newFont)) {
        goto end;
    }

end:
    if (code) {
        dbc_fontDestroy(font);
    }

    cmd->handleOut = code ? DBC_INVALID_RESOURCE : handle;
    return ERR_SUCCESS;
}

static ErrorCode dbc_cmdCreateText(DBCVkSystem* self, DBCCmdCreateText* cmd) {
    ErrorCode code = ERR_SUCCESS;

    DBCVkText newTextObj = {0};
    dbc_vkTextCreate(self, &newTextObj);

    DBCResourceHandle handle = dbc_resourceSetType(self->nextHandle++, DBC_RESOURCE_TYPE_TEXT_BUFFER);
    try(dbc_vkResourceCreate(self, handle, &newTextObj)) {
        goto end;
    }

end:
    cmd->textOut = code == ERR_SUCCESS ? handle : DBC_INVALID_RESOURCE;
    return code;
}

static ErrorCode dbc_cmdSetText(DBCVkSystem* self, DBCCmdSetText* cmd) {
    DBCVkText* text = dbc_vkResourceGet(self, cmd->text);
    if (!text) { return ERR_NO_TEXT; }

    if (text->text) {
        dbc_free(self->base.allocator, text->text);
        dbc_fontDestroyShapedText(text->shapedText);

        text->text = NULL;
        text->view = (strview){0};
        text->shapedText = NULL;
    }

    text->text = dbc_strdup(self->base.allocator, cmd->contents);
    text->view = dbc_strviewFrom(text->text);
    text->dirty = true;

    return ERR_SUCCESS;
}

static ErrorCode dbc_cmdGetText(DBCVkSystem* self, DBCCmdGetText* cmd) {
    DBCVkText* text = dbc_vkResourceGet(self, cmd->text);
    if (!text) { return ERR_NO_TEXT; }

    cmd->textOut = text->view;
    return ERR_SUCCESS;
}

static ErrorCode cmdDrawText(DBCVkSystem* self, DBCVkRenderSource* src, DBCCmdDrawText* cmd) {
    ErrorCode code;
    DBC_SCRATCH_PUSH();

    DBCVkFramebuffer* fb = dbc_vkSourceCurrentFrame(src);

    DBCVkFont* font = dbc_vkResourceGet(self, cmd->font);
    if (!font) {
        VK_ERROR(self->vklog, "Failed to locate font {uint32_t}", cmd->font);
        code = ERR_NO_FONT;
        goto end;
    }

    DBCVkText* text = dbc_vkResourceGet(self, cmd->text);
    if (!text) {
        VK_ERROR(self->vklog, "Failed to locate text {uint32_t}", cmd->text);
        code = ERR_NO_TEXT;
        goto end;
    }

    if (text->dirty || text->lastFont != font->handle) {
        try(dbc_vkTextUpdate(self, text, font)) {
            goto end;
        }
    }

    float offsetX = cmd->pos[0], offsetY = cmd->pos[1];
    const DBCLayoutText* layoutText = text->layoutText;

    if (cmd->extension) {
        DBCRenderExtension* ext = cmd->extension;

        while (ext) {
            switch (ext->type) {
                case DBC_RENDEXT_DEBUG_BOUNDING_BOX: {
                    DBCRenderExtDebugBoundingBox* bext = (DBCRenderExtDebugBoundingBox*)ext;

                    DBCCmdDrawSquare cmdSquare = {
                        .type = DBC_CMD_DRAW_SQUARE,
                        .x = layoutText->boundingBox[0] + offsetX,
                        .y = layoutText->boundingBox[1] + offsetY,
                        .w = layoutText->boundingBox[2] * cmd->scale,
                        .h = layoutText->boundingBox[3] * cmd->scale,
                        .color = bext->color
                    };

                    try(cmdDrawSquare(self, src, &cmdSquare)) {
                        VK_WARN(self->vklog, "Failed to draw bounding box for text {uint32_t}", cmd->text);
                        code = ERR_SUCCESS;
                    }
                    break;
                }
                case DBC_RENDEXT_DEBUG_BASELINE: {
                    DBCRenderExtDebugBaseline* bext = (DBCRenderExtDebugBaseline*)ext;

                    DBCCmdDrawSquare cmdSquare = {
                        .type = DBC_CMD_DRAW_SQUARE,
                        .x = (layoutText->baseline[0] * cmd->scale) + offsetX,
                        .y = (layoutText->baseline[1] * cmd->scale) + offsetY,
                        .w = layoutText->baseline[2] * cmd->scale,
                        .h = bext->height,
                        .color = bext->color
                    };

                    try(cmdDrawSquare(self, src, &cmdSquare)) {
                        VK_WARN(self->vklog, "Failed to draw bounding box for text {uint32_t}", cmd->text);
                        code = ERR_SUCCESS;
                    }
                    break;
                }
                case DBC_RENDEXT_LAYOUT_METRICS: {
                    DBCRenderExtLayoutMetrics* lext = (DBCRenderExtLayoutMetrics*)ext;

                    lext->blockWidth = layoutText->boundingBox[2];
                    lext->blockHeight = layoutText->boundingBox[3];

                    break;
                }
                default: {
                    VK_WARN(self->vklog, "Ignoring unsupported extension for draw text: {uin32_t}", ext->type);
                    continue;
                }

            }


            ext = ext->next;
        }
    }

    if (text->view.len == 0) {
        code = ERR_SUCCESS;
        goto end;
    }


    DBCResourceHandle textMat =
        text->dynamicHint && text->view.len < DBCVK_TEXT_BATCHING_THRESHOLD ?
            self->assets.internalMaterials[DBCVK_INTERNALMAT_TEXT_PUSH] :
            self->assets.internalMaterials[DBCVK_INTERNALMAT_TEXT_MESH];

    try(dbc_vkStateBindMaterial(self, &self->state, src, textMat)) {
        VK_ERROR(self->vklog, "Failed to bind font material: {code}", code);

        VK_VERBOSE(self->vklog, "Known materials:");
        foreach(DBCVkMaterial*, mat, &self->assets.materials) {
            DBCResourceHandle baseHandle = dbc_resourceBaseHandle(mat->handle);

            VK_VERBOSE(self->vklog, "Material {char*} - {uint64_t} ({uint64_t})", mat->assetTag, baseHandle, mat->handle);
            DBCVkShader* shader = dbc_stableArrayAt(&self->assets.shaders, dbc_resourceBaseHandle(mat->shader));

            if (!shader) {
                VK_VERBOSE(self->vklog, "   No shader");
            }
            else {
                VK_VERBOSE(self->vklog, "   Shader {char*} - {uint64_t} ({uint64_t})", shader->assetTag, dbc_resourceBaseHandle(shader->handle), shader->handle);
            }
        }
        goto end;
    }

    try(dbc_vkStateBindFontTexture(self, &self->state, src, cmd->font)) {
        VK_ERROR(self->vklog, "Failed to bind font texture: {code}", code);
        goto end;
    }

    DBCVkMaterial* mat = dbc_vkResourceGet(self, textMat);
    if (!mat) {
        code = ERR_NO_MATERIAL;
        goto end;
    }

    DBCVkShader* shader = dbc_vkResourceGet(self, mat->shader);
    if (!shader) {
        code = ERR_NO_SHADER;
        goto end;
    }


    if (shader->requirements & DBCVK_SHADER_REQUIREMENTS_MESH) {
        if (!text->mesh.vertexBuffer.buffer) {
            VK_WARN(self->vklog, "Text mesh not computed");
            code = ERR_NO_MESH;
            goto end;
        }

        if (shader->requirements & DBCVK_SHADER_REQUIREMENTS_PUSH) {
            uint8_t* pushBase = dbc_alloc(dbc_scratchAllocator(), shader->pushBlockSize);
            uint8_t* pushBlock = pushBase;

            for (size_t i = 0; i < DBCVK_SHADER_PUSH_FLAG_COUNT; i++) {
                if (((1u << i) & shader->pushInterface) == 0) {
                    continue;
                }

                switch (1u << i) {
                    case DBCVK_SHADER_PUSH_INTERFACE_TRANSFORM: {
                        mat4 m;
                        dbc_mat4Identity(m);

                        vec4 dir = { cmd->pos[0], cmd->pos[1], 0.0f };
                        dbc_mat4TranslateInPlace(m, dir);
                        dbc_mat4ScaleInPlace(m, (vec3){cmd->scale, cmd->scale, cmd->scale});

                        float* fptr = (float*)pushBlock;
                        memcpy(fptr, m, sizeof(m));

                        pushBlock += sizeof(m);
                        break;
                    }
                    case DBCVK_SHADER_PUSH_INTERFACE_COLOR: {
                        float* fptr = (float*)pushBlock;
                        fptr[0] = cmd->color.r;
                        fptr[1] = cmd->color.g;
                        fptr[2] = cmd->color.b;
                        fptr[3] = cmd->color.a;
                        pushBlock += sizeof(float) * 4;
                        break;
                    }
                    case DBCVK_SHADER_PUSH_INTERFACE_FLAGS_TEX: {
                        uint32_t* iptr = (uint32_t*)pushBlock;
                        *iptr = self->state.textureFlags;
                        pushBlock += sizeof(uint32_t);
                        break;
                    }
                    default:
                        VK_ERROR(self->vklog, "Unable to supply push constant for text draw command: {char*}", dbc_vkShaderPushInterfaceFlagName(1u << i));
                        code = ERR_PUSH_DATA_MISMATCH;
                        goto end;
                }
            }

            vkCmdPushConstants(
                fb->commandBuffer,
                shader->layout,
                VK_SHADER_STAGE_ALL,
                0,
                shader->pushBlockSize,
                pushBase
            );
        }

        try(dbc_vkStateBindMeshDirect(self, &self->state, src, &text->mesh)) {
            goto end;
        }

        vkCmdDrawIndexed(fb->commandBuffer, text->mesh.indexCount, 1, 0, 0, 0);
    }
    else {
        DBC_ASSERT(shader->requirements & DBCVK_SHADER_REQUIREMENTS_PUSH, "Shader does not require a mesh nor push constants");
        const DBCLayoutText* layoutText = text->layoutText;

        for (size_t i = 0; i < layoutText->quadCount; i++) {
            const DBCTextQuad* quad = &layoutText->quads[i];

            uint8_t* pushBase = dbc_alloc(dbc_scratchAllocator(), shader->pushBlockSize);
            uint8_t* pushBlock = pushBase;

            for(size_t j = 0; j < DBCVK_SHADER_PUSH_FLAG_COUNT; j++) {
                if (((1u << i) & shader->pushInterface) == 0) {
                    continue;
                }

                switch(1u << j) {
                    case DBCVK_SHADER_PUSH_INTERFACE_EXTENT_SCREEN: {
                        vec4 xywh = {
                            (quad->pos[0] * cmd->scale) + offsetX, // Apply scale first to shrink the zone, then offset to location
                            (quad->pos[1] * cmd->scale) + offsetY,
                            quad->pos[2] * cmd->scale,
                            quad->pos[3] * cmd->scale
                        };

                        memcpy(pushBlock, xywh, sizeof(vec4));
                        pushBlock += sizeof(vec4);
                        break;
                    }
                    case DBCVK_SHADER_PUSH_INTERFACE_COLOR: {
                        float* fptr = (float*)pushBlock;
                        memcpy(fptr, quad->color, sizeof(vec4));
                        pushBlock += sizeof(vec4);
                        break;
                    }
                    case DBCVK_SHADER_PUSH_INTERFACE_EXTENT_TEX: {
                        float* fptr = (float*)pushBlock;
                        memcpy(fptr, quad->tex, sizeof(vec4));
                        pushBlock += sizeof(vec4);
                        break;
                    }
                    case DBCVK_SHADER_PUSH_INTERFACE_FLAGS_TEX: {
                        uint32_t* iptr = (uint32_t*)pushBlock;
                        *iptr = self->state.textureFlags;
                        pushBlock += sizeof(uint32_t);
                        break;
                    }
                    default:
                        VK_ERROR(self->vklog, "Unable to supply push constant for text draw command: {char*}", dbc_vkShaderPushInterfaceFlagName(1u << i));
                        code = ERR_PUSH_DATA_MISMATCH;
                        goto end;
                }
            }

            vkCmdPushConstants(
                fb->commandBuffer,
                shader->layout,
                VK_SHADER_STAGE_ALL,
                0,
                shader->pushBlockSize,
                pushBase
            );

            vkCmdDraw(fb->commandBuffer, 4, 1, 0, 0);
        }
    }

end:
    DBC_SCRATCH_POP();
    return code;
}

static ErrorCode cmdQueryInfo(DBCVkSystem* self, DBCCmdQueryInfo* cmd) {
    cmd->api = DBC_RENDERAPI_VULKAN;
    cmd->vulkan.deviceID = self->physicalDeviceInfo.deviceID;
    cmd->vulkan.deviceName = dbc_strviewFromC(self->physicalDeviceInfo.properties.deviceName);
    cmd->vulkan.vram = self->physicalDeviceInfo.memoryProperties.memoryHeaps[self->physicalDeviceInfo.localHeapIndex].size;

    return ERR_SUCCESS;
}

static ErrorCode cmdSetScissor(DBCVkSystem* self, DBCVkRenderSource* src, DBCCmdSetScissor* cmd) {
    vec4 zeros;
    dbc_vec4Zero(zeros);

    DBCVkFramebuffer* fb = dbc_vkSourceCurrentFrame(src);

    VkRect2D area;

    if (dbc_vec4Equal(cmd->rect, zeros)) {
        area = (VkRect2D){
            .extent = src->extent
        };
    }
    else {
        area = (VkRect2D){
            .offset = {
                .x = cmd->rect[0],
                .y = cmd->rect[1],
            },
            .extent = {
                .width = cmd->rect[2],
                .height = cmd->rect[3]
            }
        };
    }

    vkCmdSetScissor(fb->commandBuffer, 0, 1, &area);

    return ERR_SUCCESS;
}

static const DBCRenderCommandType supportedCommands[] = {
    DBC_CMD_ACK,
    DBC_CMD_FETCH_WINDOW_RENDERSOURCE,
    DBC_CMD_FRAME_BEGIN,
    DBC_CMD_RENDER_PASS_BEGIN,
    DBC_CMD_RENDER_PASS_END,
    DBC_CMD_SHADER_CREATE,
    DBC_CMD_MATERIAL_CREATE,
    DBC_CMD_UNIFORM_SET,
    DBC_CMD_MESH_CREATE,
    DBC_CMD_MESH_DRAW_TRANSFORM,
    DBC_CMD_VIEW_SET,
    DBC_CMD_PROJECTION_SET,
    DBC_CMD_DRAW_SQUARE,
    DBC_CMD_TEXTURE_CREATE,
    DBC_CMD_DRAW_CUBE,
    DBC_CMD_CREATE_FONT_FILE,
    DBC_CMD_DRAW_TEXT,
    DBC_CMD_QUERY_INFO,
    DBC_CMD_QUERY_SUPPORTED,
    DBC_CMD_SET_SCISSOR,
};

ErrorCode dbc_vkSystemSubmit(DBCRenderSystem* s, DBCRenderSource* src, DBCRenderCommand* cmd) {
    DBCVkSystem* self = (DBCVkSystem*)s;
    DBCVkRenderSource* source = (DBCVkRenderSource*)src;



    switch(cmd->type) {
        default: return ERR_COMMAND_UNKNOWN;

        case DBC_CMD_ACK: return ERR_SUCCESS;
        case DBC_CMD_FETCH_WINDOW_RENDERSOURCE: return cmdFetchWindowRenderSource(self, (DBCCmdFetchWindowRenderSource*)cmd);
        case DBC_CMD_FRAME_BEGIN: return cmdFrameBegin(self, src);
        case DBC_CMD_RENDER_PASS_BEGIN: return cmdRenderPassBegin(self, src, (DBCCmdRenderPassBegin*)cmd);
        case DBC_CMD_RENDER_PASS_END: return cmdRenderPassEnd(self, src);
        case DBC_CMD_FRAME_END: return cmdFrameEnd(self, src);
        case DBC_CMD_SHADER_CREATE: return cmdShaderCreate(self, (DBCCmdShaderCreate*)cmd);
        //case DBC_CMD_SHADER_GLSL_CREATE: return cmdShaderGLSLCreate(self, (DBCCmdGLSLShaderCreate*)cmd);
        case DBC_CMD_MATERIAL_CREATE: return cmdMaterialCreate(self, (DBCCmdMaterialCreate*)cmd);
        case DBC_CMD_UNIFORM_SET: return cmdUniformSet(self, (DBCCmdUniformSet*)cmd);
        case DBC_CMD_MESH_CREATE: return cmdMeshCreate(self, (DBCCmdMeshCreate*)cmd);
        case DBC_CMD_MESH_DRAW_TRANSFORM: return cmdMeshDrawTransform(self, source, (DBCCmdMeshDrawTransform*)cmd);
        case DBC_CMD_VIEW_SET: return cmdSetView(self, (DBCCmdSetView*)cmd);
        case DBC_CMD_PROJECTION_SET: return cmdSetProjection(self, (DBCCmdSetProjection*)cmd);
        case DBC_CMD_DRAW_SQUARE: return cmdDrawSquare(self, source, (DBCCmdDrawSquare*)cmd);
        case DBC_CMD_TEXTURE_CREATE: return cmdCreateTexture(self, (DBCCmdTextureCreate*)cmd);
        case DBC_CMD_DRAW_CUBE: return cmdDrawCube(self, source, (DBCCmdDrawCube*)cmd);
        case DBC_CMD_CREATE_FONT_FILE: return cmdCreateFontFile(self, (DBCCmdCreateFontFile*)cmd);
        case DBC_CMD_DRAW_TEXT: return cmdDrawText(self, source, (DBCCmdDrawText*)cmd);
        case DBC_CMD_QUERY_INFO: return cmdQueryInfo(self, (DBCCmdQueryInfo*)cmd);
        case DBC_CMD_CREATE_TEXT: return dbc_cmdCreateText(self, (DBCCmdCreateText*)cmd);
        case DBC_CMD_SET_TEXT: return dbc_cmdSetText(self, (DBCCmdSetText*)cmd);
        case DBC_CMD_GET_TEXT: return dbc_cmdGetText(self, (DBCCmdGetText*)cmd);
        case DBC_CMD_SET_SCISSOR: return cmdSetScissor(self, source, (DBCCmdSetScissor*)cmd);


        case DBC_CMD_QUERY_SUPPORTED: {
            DBCCmdQuerySupported* query = (DBCCmdQuerySupported*)cmd;
            for (size_t i = 0; i < arraylen(supportedCommands); i++) {
                if (supportedCommands[i] == query->typeToCheck) {
                    query->supportedOut = true;
                    return ERR_SUCCESS;
                }
            }

            query->supportedOut = false;
            return ERR_SUCCESS;
        }
    }
}