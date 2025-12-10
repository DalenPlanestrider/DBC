#include "dbc/render/vulkan/vkrenderer.h"
#include "dbc/format/glsl.h"
#include "dbc/render/vulkan/vkshader.h"
#include "dbc/render/vulkan/vkmaterial.h"
#include "dbc/render/vulkan/vkmesh.h"
#include "dbc/render/vulkan/vktexture.h"


#define VK_VERBOSE(...) dbc_logWrite(self->vklog, DBC_LOGLEVEL_VERBOSE, __VA_ARGS__)
#define VK_TRACE(...) dbc_logWrite(self->vklog, DBC_LOGLEVEL_TRACE, __VA_ARGS__)
#define VK_INFO(...) dbc_logWrite(self->vklog, DBC_LOGLEVEL_INFO, __VA_ARGS__)
#define VK_WARN(...) dbc_logWrite(self->vklog, DBC_LOGLEVEL_WARN, __VA_ARGS__)
#define VK_ERROR(...) dbc_logWrite(self->vklog, DBC_LOGLEVEL_ERROR, __VA_ARGS__)
#define VK_FATAL(...) dbc_logWrite(self->vklog, DBC_LOGLEVEL_FATAL, __VA_ARGS__)



ErrorCode __dbc_cmdShaderSPIRVCreate(VkRenderer* self, DBCOptWindow* window, DBCCmdSpirvShaderCreate* cmd) {
    ErrorCode code = ERR_SUCCESS;
    VkShader* shader;

    if ((code = dbc_vkShaderInit(self, cmd->stages, cmd->stageCount, &shader))) {
        cmd->handleOut = -1;
        return code;
    }

    ResourceHandle handle = self->assetStorage.insertShader(&self->assetStorage, shader);
    if (handle < 0) {
        shader->deinit(shader, self);
        VK_WARN("Shader successfully created, but dropped by the asset container");
    }

    cmd->handleOut = handle;

    return ERR_SUCCESS;
}

ErrorCode __dbc_cmdShaderGLSLCreate(VkRenderer* self, DBCOptWindow* window, DBCCmdGLSLShaderCreate* cmd) {
    if (!dbc_glslToSPIRVCompilerAvailable()) { return ERR_BAD_ENVIRON; }

    DBC_SCRATCH_PUSH();

    DBCShaderStage* stages = dbc_alloc(dbc_scratchAllocator(), cmd->stageCount * sizeof(DBCShaderStage));
    if (!stages) { return ERR_ALLOC_FAIL; }

    GLSLContext ctx = {
        .allocator = dbc_scratch
    };

    ErrorCode code;
    for(size_t i = 0; i < cmd->stageCount; i++) {
        DBCOptSPIRVResult result = dbc_glslCompileToSPIRV(cmd->stages[i].source, (GLSLStageType)cmd->stages[i].type, &ctx);
        if (!result.valid) {
            code = result.code;
            DBC_SCRATCH_POP();
            return code;
        }

        stages[i].code = result.value.spirv;
        stages[i].len = result.value.spirvLen;
        stages[i].type = cmd->stages[i].type;
    }

    DBCCmdSpirvShaderCreate spvcmd = {
        .type = DBC_CMD_SHADER_SPIRV_CREATE,
        .stages = stages,
        .stageCount = cmd->stageCount,
    };

    code = __dbc_cmdShaderSPIRVCreate(self, window, &spvcmd);
    cmd->handleOut = spvcmd.handleOut;

    DBC_SCRATCH_POP();

    return code;
}

ErrorCode __dbc_cmdMaterialCreate(VkRenderer* self, DBCOptWindow* window, DBCCmdMaterialCreate* cmd) {
    VkMaterial* mat = NULL;
    ErrorCode code;

    if ((code = dbc_vkMaterialInit(self, cmd->shader, cmd->textures, cmd->textureCount, &mat))) {
        return code;
    }

    DBC_ASSERT(mat != NULL, "Invalid state during material creation. Received null material without error");

    if ((cmd->handleOut = self->assetStorage.insertMaterial(&self->assetStorage, mat)) < 0) {
        mat->deinit(mat, self);
        VK_WARN("Material successfully created, but dropped by the asset container");
        return ERR_CONTAINER_FAIL;
    }

    return ERR_SUCCESS;
}

ErrorCode __dbc_cmdMeshCreate(VkRenderer* self, DBCOptWindow* window, DBCCmdMeshCreate* cmd) {
    VkMesh* mesh;
    ErrorCode code;

    if ((code = dbc_vkMeshInit(self, window, &cmd->data, &mesh))) {
        return code;
    }

    if ((cmd->handleOut = self->assetStorage.insertMesh(&self->assetStorage, mesh)) < 0) {
        mesh->deinit(mesh, self);
        VK_WARN("Mesh successfully created, but dropped by the asset container");
    }

    return ERR_SUCCESS;
}

ErrorCode __dbc_cmdFrameBegin(VkRenderer* self, DBCOptWindow* window, DBCRenderCommand* cmd) {
    self->windowManager.makeActive(&self->windowManager, window);
    VkWindowData* data = self->windowManager.windowData(&self->windowManager, window);

    return data->frameManagement.nextFrame(data, self);
}




ErrorCode __dbc_cmdFrameEnd(VkRenderer* self, DBCOptWindow* window, DBCRenderCommand* cmd) {
    if (self->windowManager.activeWindow != window) { return ERR_INVALID_STATE; }
    VkWindowData* data = self->windowManager.windowData(&self->windowManager, window);

    return data->frameManagement.presentCurrentFrame(data, self);
}

ErrorCode __dbc_cmdUniformSet(VkRenderer* self, DBCOptWindow* window, DBCCmdUniformSet* cmd) {
    PARAM_CHECK(cmd->data && cmd->dataLen > 0, return ERR_ILLEGAL_PARAMS; );

    VkMaterial* mat = self->assetStorage.getMaterial(&self->assetStorage, cmd->material);
    if (!mat) { return ERR_NO_MATERIAL; }

    ErrorCode code;
    if ((code = mat->setUniform(mat, self, cmd->uniformName, cmd->data, cmd->dataLen))) {
        return code;
    }

    return ERR_SUCCESS;
}


ErrorCode __dbc_cmdRenderPassBegin(VkRenderer* self, DBCOptWindow* window, DBCCmdRenderPassBegin* cmd) {
    VkWindowData* data = window->scope;
    VkCompositeFramebuffer* fb = data->frameManagement.currentFrameBuffer(data);
    VkFrameState* fs = data->frameManagement.currentFrameState(data);
    VkCommandBuffer cmdbuffer = fs->commandBuffer;

    if (VK_OPT_EXT_DYNAMIC_RENDER_SUPPORTED) {

        VkRenderingAttachmentInfo infos[] = {
            {
                .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                .imageView = fb->views[VK_FRAMEBUFFER_COLOR_INDEX],
                .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                .loadOp = (cmd->clear & DBC_WINATTACHMENT_COLOR) ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD,
                .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
                .clearValue = { .color = {.float32 = { window->clearColor[0], window->clearColor[1], window->clearColor[2], window->clearColor[3] }}}
            },
            {
                .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                .imageView = fb->views[VK_FRAMEBUFFER_DEPTH_INDEX],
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
        };

        VkRenderingInfo renderingInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
            .renderArea = {
                .offset = {0, 0},
                .extent = data->windowState.swapExtent
            },
            .layerCount = 1,
            .colorAttachmentCount = (cmd->drawTo & DBC_WINATTACHMENT_COLOR) ? 1 : 0,
            .pColorAttachments = (cmd->drawTo & DBC_WINATTACHMENT_COLOR) ? &infos[0] : NULL,
            .pDepthAttachment = (cmd->drawTo & DBC_WINATTACHMENT_DEPTH) ? &infos[1] : NULL,
            .pStencilAttachment = (cmd->drawTo & DBC_WINATTACHMENT_STENCIL) ? &infos[2] : NULL
        };

        vkCmdBeginRenderingKHR(cmdbuffer, &renderingInfo);
    }
    else {
        VkRenderPass pass = self->windowManager.renderPass;

        if (pass == VK_NULL_HANDLE) {
            return ERR_NO_MATCH;
        }

        VkClearValue clearValue = {0};
        memcpy(clearValue.color.float32, window->clearColor, 4 * sizeof(float));

        VkRenderPassBeginInfo passBeginInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
            .renderPass = pass,
            .framebuffer = fb->framebuffer,
            .renderArea = {
                .offset = {0, 0},
                .extent = data->windowState.swapExtent
            },
            .clearValueCount = 1,
            .pClearValues = &clearValue
        };

        vkCmdBeginRenderPass(cmdbuffer, &passBeginInfo, VK_SUBPASS_CONTENTS_INLINE);
    }

    fs->currentPass = cmd->drawTo;
    return ERR_SUCCESS;
}

ErrorCode __dbc_cmdRenderPassEnd(VkRenderer* self, DBCOptWindow* window) {
    VkWindowData* data = window->scope;
    VkFrameState* fs = data->frameManagement.currentFrameState(data);

    VkCommandBuffer buffer = fs->commandBuffer;

    if (VK_OPT_EXT_DYNAMIC_RENDER_SUPPORTED) {
        vkCmdEndRenderingKHR(buffer);
    }
    else {
        vkCmdEndRenderPass(buffer);
    }

    fs->currentPass = DBC_WINATTACHENT_NONE;
    return ERR_SUCCESS;
}

ErrorCode __dbc_cmdMeshDrawTransform(VkRenderer* self, DBCOptWindow* window, DBCCmdMeshDrawTransform* cmd) {
    VkWindowData* data = self->windowManager.windowData(&self->windowManager, window);
    VkFrameState* fs = data->frameManagement.currentFrameState(data);

    VkCommandBuffer cmdbuffer = fs->commandBuffer;

    ErrorCode code;

    if ((code = fs->vtable.bindMaterial(fs, self, data, cmd->material))) {
        return code;
    }

    VkMesh* mesh = self->assetStorage.getMesh(&self->assetStorage, cmd->mesh);
    if (!mesh) { return ERR_NO_MESH; }

    if (fs->currentMesh != cmd->mesh) {
        VkBuffer vertexBuffers[] = { mesh->vertexBuffer.buffer };
        VkDeviceSize offsets[] = { 0 };

        vkCmdBindVertexBuffers(cmdbuffer, 0, 1, vertexBuffers, offsets);

        if (mesh->indexCount > 0) {
            vkCmdBindIndexBuffer(cmdbuffer, mesh->indexBuffer.buffer, 0, VK_INDEX_TYPE_UINT32);
        }

        fs->currentMesh = cmd->mesh;
    }

    if (mesh->indexCount == 0) {
        vkCmdDraw(cmdbuffer, mesh->vertexCount, 1, 0, 0);
    }
    else {
        vkCmdDrawIndexed(cmdbuffer, mesh->indexCount, 1, 0, 0, 0);
    }

    return ERR_SUCCESS;


    /*
    VkWindowData* data = window->scope;
    VkCommandBuffer cmdbuffer = data->frameCommandBuffers[data->imgIndex];
    VkCompositeFramebuffer* fb = &data->compositeFramebuffers[data->imgIndex];


    if (fb->currentMaterial != cmd->material) {
        VkMaterial* mat = self->assetStorage.getMaterial(&self->assetStorage, cmd->material);
        if (!mat) { return ERR_NO_MATERIAL; }

        if (fb->currentShader != mat->shader) {
            VkShader* shader = self->assetStorage.getShader(&self->assetStorage, mat->shader);
            if (!shader) { return ERR_NO_SHADER; }
            vkCmdBindPipeline(cmdbuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, shader->pipeline);

            VkViewport viewport = {
                .width = (float)data->swapExtent.width,
                .height = (float)data->swapExtent.height,
                .maxDepth = 1.0f
            };

            vkCmdSetViewport(cmdbuffer, 0, 1, &viewport);

            VkRect2D scissor = {
                .extent = data->swapExtent
            };

            vkCmdSetScissor(cmdbuffer, 0, 1, &scissor);

            fb->currentShader = mat->shader;
        }

        fb->currentMaterial = cmd->material;
    }

    VkMesh* mesh = self->assetStorage.getMesh(&self->assetStorage, cmd->mesh);
    if (!mesh) { return ERR_NO_MESH; }

    if (fb->currentMesh != cmd->mesh) {
        VkBuffer vertexBuffers[] = { mesh->vertexBuffer.buffer };
        VkDeviceSize offsets[] = { 0 };

        vkCmdBindVertexBuffers(cmdbuffer, 0, 1, vertexBuffers, offsets);

        if (mesh->indexCount > 0) {
            vkCmdBindIndexBuffer(cmdbuffer, mesh->indexBuffer.buffer, 0, VK_INDEX_TYPE_UINT32);
        }

        fb->currentMesh = cmd->mesh;
    }

    if (mesh->indexCount == 0) {
        vkCmdDraw(cmdbuffer, mesh->vertexCount, 1, 0, 0);
    }
    else {
        vkCmdDrawIndexed(cmdbuffer, mesh->indexCount, 1, 0, 0, 0);
    }

    return ERR_SUCCESS;
    */
}

ErrorCode __dbc_cmdTextureCreate(VkRenderer* self, DBCOptWindow* window, DBCCmdTextureCreate* cmd) {
    VkTexture* texture = NULL;
    ErrorCode code;

    VkWindowData* data = self->windowManager.windowData(&self->windowManager, window);

    if ((code = dbc_vkTextureInit(data->allocator, self, data, &cmd->data, &texture))) {
        return code;
    }

    ssize_t handle = self->assetStorage.insertTexture(&self->assetStorage, texture);
    if (handle < 0) { return ERR_CONTAINER_FAIL; }

    cmd->handleOut = handle;
    return ERR_SUCCESS;
}

ErrorCode __dbc_vkMethodDispatch(DBCRendererVtable* s, DBCOptWindow* window, DBCRenderCommand* command) {
    VkRenderer* self = (VkRenderer*)s;

    switch(command->type) {
        case DBC_CMD_ACK: return ERR_SUCCESS;
        case DBC_CMD_SHADER_GLSL_CREATE:
            return __dbc_cmdShaderGLSLCreate(self, window, (DBCCmdGLSLShaderCreate*)command);
        case DBC_CMD_SHADER_SPIRV_CREATE:
            return __dbc_cmdShaderSPIRVCreate(self, window, (DBCCmdSpirvShaderCreate*)command);
        case DBC_CMD_TEXTURE_CREATE:
            return __dbc_cmdTextureCreate(self, window, (DBCCmdTextureCreate*)command);
        case DBC_CMD_MATERIAL_CREATE:
            return __dbc_cmdMaterialCreate(self, window, (DBCCmdMaterialCreate*)command);
        case DBC_CMD_MESH_CREATE:
            return __dbc_cmdMeshCreate(self, window, (DBCCmdMeshCreate*)command);
        case DBC_CMD_FRAME_BEGIN:
            return __dbc_cmdFrameBegin(self, window, command);
        case DBC_CMD_FRAME_END:
            return __dbc_cmdFrameEnd(self, window, command);
        case DBC_CMD_UNIFORM_SET:
            return __dbc_cmdUniformSet(self, window, (DBCCmdUniformSet*)command);
        case DBC_CMD_RENDER_PASS_BEGIN:
            return __dbc_cmdRenderPassBegin(self, window, (DBCCmdRenderPassBegin*)command);
        case DBC_CMD_RENDER_PASS_END:
            return __dbc_cmdRenderPassEnd(self, window);
        case DBC_CMD_MESH_DRAW_TRANSFORM:
            return __dbc_cmdMeshDrawTransform(self, window, (DBCCmdMeshDrawTransform*)command);
        default:
            return ERR_COMMAND_UNKNOWN;
    }

    return ERR_UNREACHABLE;
}