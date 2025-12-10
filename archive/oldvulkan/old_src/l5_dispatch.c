#include "dbc/render/vulkan/l0_util.h"
#include "dbc/render/vulkan/l1_base.h"
#include "dbc/render/vulkan/l2_window.h"
#include "dbc/render/vulkan/l3_alloc.h"
#include "dbc/render/vulkan/l4_asset.h"
#include "dbc/render/vulkan/l5_dispatch.h"

#include "dbc/format/glsl.h"















static ErrorCode __dbc_vkCmdShaderCreate(DBCVulkanRenderer* vk, DBCOptWindow* window, DBCCmdSpirvShaderCreate* cmd) {
    VkAssets* assets = vk->assets;

    VkOptShader opt = dbc_vkShaderInit(vk, cmd->stages, cmd->stageCount);

    if (!opt.valid) {
        cmd->handleOut = -1;
        return opt.code;
    }

    cmd->handleOut = dbc_vkAddShader(assets, &opt.shader);
    
    return ERR_SUCCESS;    
}

static ErrorCode __dbc_vkCmdFrameBegin(DBCVulkanRenderer* vk, DBCOptWindow* window) {
    VkCommandBufferBeginInfo beginInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO
    };

    VkWindowScope* scope = window->scope;
    vkWaitForFences(vk->device, 1, &scope->imgInFlight[scope->curFrame], VK_TRUE, UINT64_MAX);
    vkResetFences(vk->device, 1, &scope->imgInFlight[scope->curFrame]);

    vkAcquireNextImageKHR(vk->device, scope->swapchain, UINT64_MAX, scope->imgAvailSemaphores[scope->curFrame], VK_NULL_HANDLE, &scope->imgIndex);

    uint32_t frameIndex = scope->curFrame;
    
    VkFrameState* curState = &scope->framestates[frameIndex];
    curState->boundMaterial = -1;
    curState->boundPipeline = -1;
    curState->boundMesh = -1;

    for(size_t i = 0; i < DBC_MAX_MATERIAL_TEXTURES; i++) {
        curState->boundTextures[i] = -1;
    }

    VkResult result;
    if ((result = vkResetCommandBuffer(scope->cmdBuffers[frameIndex], 0)) != VK_SUCCESS) {
        VK_ERROR("Failed to reset window command buffer");
        return ERR_SYSCALL_FAIL;
    }

    if ((result = vkBeginCommandBuffer(scope->cmdBuffers[frameIndex], &beginInfo)) != VK_SUCCESS) {
        VK_ERROR("Failed to begin window command buffer");
        return ERR_SYSCALL_FAIL;
    }

    VkRenderPassBeginInfo renderPassInfo = {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
        .renderPass = vk->renderPass,
        .framebuffer = scope->framebuffers[scope->imgIndex],
        .renderArea = {
            .offset = {0, 0},
            .extent = scope->swapExtent
        },
        .clearValueCount = 1,
        .pClearValues = &scope->clearColor
    };

    vkCmdBeginRenderPass(scope->cmdBuffers[frameIndex], &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);

    return ERR_SUCCESS;
}

static ErrorCode __dbc_vkCmdFrameEnd(DBCVulkanRenderer* vk, DBCOptWindow* window) {
    VkWindowScope* scope = window->scope;

    uint32_t frameIndex = scope->curFrame;
    
    vkCmdEndRenderPass(scope->cmdBuffers[frameIndex]);

    VkResult result;
    if ((result = vkEndCommandBuffer(scope->cmdBuffers[frameIndex])) != VK_SUCCESS) {
        return ERR_SYSCALL_FAIL;
    }


    // These semaphores must be addressed by the actual swapchain image index, don't change!
    VkSemaphore waitSemaphores[] = { scope->imgAvailSemaphores[scope->curFrame] };
    VkSemaphore signalSemaphores[] = { scope->imgFinishedSemaphores[scope->curFrame] };
    VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };

    VkSubmitInfo submitInfo = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = waitSemaphores,
        .pWaitDstStageMask = waitStages,
        .commandBufferCount = 1,
        .pCommandBuffers = &scope->cmdBuffers[frameIndex],
        .signalSemaphoreCount = 1,
        .pSignalSemaphores = signalSemaphores
    };


    if ((result = vkQueueSubmit(vk->graphicsQueue, 1, &submitInfo, scope->imgInFlight[scope->curFrame])) != VK_SUCCESS) {
        VK_WARN("Failed to submit draw queue");
        return ERR_SYSCALL_FAIL;
    }

    VkSwapchainKHR swapchains[] = { scope->swapchain };

    VkPresentInfoKHR presentInfo = {
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = signalSemaphores,
        .swapchainCount = 1,
        .pSwapchains = swapchains,
        .pImageIndices = &scope->imgIndex
    };

    vkQueuePresentKHR(vk->presentQueue, &presentInfo);

    #if 1
    scope->curFrame = (scope->curFrame + 1) % scope->maxFrames;  // Limit ourselves to 2 frames
    #else
    scope->curFrame = (scope->curFrame + 1) % scope->swapImageCount;
    #endif


    return ERR_SUCCESS;
}

static ErrorCode __dbc_vkCmdDrawShaderDraw(DBCVulkanRenderer* vk, DBCOptWindow* window, DBCCmdShaderDraw* cmd) {
    VkWindowScope* scope = window->scope;

    uint32_t frameIndex = scope->curFrame;

    ErrorCode code = dbc_vkUtilBindMaterial(vk, window, cmd->material);
    if (code != ERR_SUCCESS) { return code; }

    vkCmdDraw(scope->cmdBuffers[frameIndex], cmd->vertexCount, 1, 0, 0);

    return ERR_SUCCESS;
}

static ErrorCode __dbc_vkCmdMeshCreate(DBCVulkanRenderer* vk, DBCOptWindow* window, DBCCmdMeshCreate* cmd) {

    size_t stride = dbc_vertexStride(&cmd->data.layout);

    #if VK_FLIP_VIEWPORT
    if (cmd->data.flags & DBC_MESH_FLAG_NO_FLIP) {
        goto noflip;
    }

    bool containsFlippables = false;
    
    for(size_t i = 0; i < cmd->data.layout.fieldCount; i++) {
        switch (cmd->data.layout.fields[i]) {
            case DBC_VERTEX_BITANGENT_VEC3:
            case DBC_VERTEX_TANGENT_VEC3:
            case DBC_VERTEX_NORMAL_VEC3:
                containsFlippables = true;
            default:
                break;
        }
    }

    if (!containsFlippables) {
        goto noflip;
    }

    VK_TRACE("Flipping model normals/tangents/bitangents");

    if (stride == 0) { return ERR_ILLEGAL_PARAMS; }

    uint8_t* vertData = cmd->data.vertexData;
    
    for(size_t i = 0; i < cmd->data.vertexCount; i++) {
        uint8_t* vertex = vertData + (i * stride);
        uint8_t* field = vertex;


        for(size_t j = 0; j < cmd->data.layout.fieldCount; j++) {
            switch(cmd->data.layout.fields[j]) {
                case DBC_VERTEX_BITANGENT_VEC3:
                case DBC_VERTEX_TANGENT_VEC3:
                case DBC_VERTEX_NORMAL_VEC3:
                    ((float*)field)[1] = -((float*)field)[1];
                    break;
                default: break;
            }
            
            field += dbc_vertexFieldSize(cmd->data.layout.fields[j]);
        }
    }

    noflip: ;
    #endif


    size_t meshVertDataSize = cmd->data.vertexCount * stride;
    size_t meshIndDataSize = cmd->data.indexCount * sizeof(uint32_t);
    size_t transferBufferSize = MAX(meshIndDataSize, meshVertDataSize);

    VkBufferCreateInfo bufInfo = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = meshVertDataSize,
        .usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE
    };

    VkAllocationCreateInfo allocInfo = {
        .usage = VK_MEM_USAGE_STATIC
    };

    // Allocate a gpu local buffer, and a transfer buffer
    // Map the transfer buffer, copy the data,
    // then copy from the transfer buf to the gpu buf
    // If we have indices, create a buffer for them too
    VkAllocatedBuffer gpuBuf = {0};
    VkAllocatedBuffer transferBuf = {0};
    VkAllocatedBuffer indexbuf = {0};

    VkResult result;
    if ((result = vk->gpuAllocator->vtable.allocBuffer(vk->gpuAllocator, &bufInfo, &allocInfo, &gpuBuf)) != VK_SUCCESS) {
        VK_ERROR("Failed to allocate gpu buffer: {vkresult}", result);
        return ERR_ALLOC_FAIL;
    }

    allocInfo.usage = VK_MEM_USAGE_UPLOAD;
    bufInfo.size = transferBufferSize;

    if ((result = vk->gpuAllocator->vtable.allocBuffer(vk->gpuAllocator, &bufInfo, &allocInfo, &transferBuf))) {
        vk->gpuAllocator->vtable.destroyBuffer(vk->gpuAllocator, &gpuBuf); 
        VK_ERROR("Failed to allocate cpu buffer: {vkresult}", result);
        return ERR_ALLOC_FAIL;
    }

    void* cpuBufferData = NULL;
    
    vkMapMemory(vk->device, transferBuf.allocation.devmem, transferBuf.allocation.offset, meshVertDataSize, 0, &cpuBufferData);
    memcpy(cpuBufferData, cmd->data.vertexData, meshVertDataSize);
    vkUnmapMemory(vk->device, transferBuf.allocation.devmem);

    dbc_vkUtilCopyBuffer(vk, (VkWindowScope*)window->scope, transferBuf.buffer, gpuBuf.buffer, meshVertDataSize);

    if (cmd->data.indexCount > 0) {
        bufInfo = (VkBufferCreateInfo){
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = meshIndDataSize,
            .usage = VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE
        };

        allocInfo.usage = VK_MEM_USAGE_STATIC;

        if ((result = vk->gpuAllocator->vtable.allocBuffer(vk->gpuAllocator, &bufInfo, &allocInfo, &indexbuf)) != VK_SUCCESS) {
            VK_ERROR("Failed to allocate index buffer: {vkresult}", result);
            vk->gpuAllocator->vtable.destroyBuffer(vk->gpuAllocator, &transferBuf);
            vk->gpuAllocator->vtable.destroyBuffer(vk->gpuAllocator, &gpuBuf);
            return ERR_ALLOC_FAIL;
        }

        vkMapMemory(vk->device, transferBuf.allocation.devmem, transferBuf.allocation.offset, meshIndDataSize, 0, &cpuBufferData);
        memcpy(cpuBufferData, cmd->data.indexData, meshIndDataSize);
        vkUnmapMemory(vk->device, transferBuf.allocation.devmem);

        dbc_vkUtilCopyBuffer(vk, (VkWindowScope*)window->scope, transferBuf.buffer, indexbuf.buffer, meshIndDataSize);
    }

    vk->gpuAllocator->vtable.destroyBuffer(vk->gpuAllocator, &transferBuf);


    VkMesh mesh = {
        .vertbuf = gpuBuf,
        .indbuf = indexbuf,
        .vertCount = cmd->data.vertexCount,
        .indCount = cmd->data.indexCount
    };

    ssize_t index = dbc_stableSparseArrayInsert(&vk->assets->meshes, &mesh);

    if (index == -1) {
        VK_ERROR("Failed to insert mesh into storage");
        vk->gpuAllocator->vtable.destroyBuffer(vk->gpuAllocator, &mesh.vertbuf);
        vk->gpuAllocator->vtable.destroyBuffer(vk->gpuAllocator, &mesh.indbuf);
    }

    cmd->handleOut = index;

    return ERR_SUCCESS;
}

static ErrorCode __dbc_vkCmdMatCreate(DBCVulkanRenderer* vk, DBCOptWindow* window, DBCCmdMaterialCreate* cmd) {
    VkWindowScope* scope = window->scope;

    VkOptMaterial omat = dbc_vkMaterialInit(vk, scope, cmd->shader, cmd->textures);

    if (!omat.valid) {
        return omat.code;
    }

    cmd->handleOut = dbc_vkAddMaterial(vk->assets, &omat.material);


    return ERR_SUCCESS;
}

static ErrorCode __dbc_vkCmdMeshDraw(DBCVulkanRenderer* vk, DBCOptWindow* window, DBCCmdMeshDraw* cmd) {
    VkWindowScope* scope = window->scope;
    uint32_t frameIndex = scope->curFrame;
    VkFrameState* curState = &scope->framestates[frameIndex];

    ErrorCode code = dbc_vkUtilBindMaterial(vk, window, cmd->material);
    if (code != ERR_SUCCESS) { return code; }

    VkMesh* mesh = dbc_stableSparseArrayAt(&vk->assets->meshes, cmd->mesh);
    if (!mesh) { return ERR_NO_MESH; }


    if (curState->boundMesh != cmd->mesh) {
        VkBuffer vertexBuffers[] = { mesh->vertbuf.buffer };
        VkDeviceSize offsets[] = { 0 };
        vkCmdBindVertexBuffers(scope->cmdBuffers[frameIndex], 0, 1, vertexBuffers, offsets);

        if (mesh->indCount > 0) {
            vkCmdBindIndexBuffer(scope->cmdBuffers[frameIndex], mesh->indbuf.buffer, 0, VK_INDEX_TYPE_UINT32);
        }

        curState->boundMesh = cmd->mesh;
    }

    if (mesh->indCount == 0) {
        vkCmdDraw(scope->cmdBuffers[frameIndex], mesh->vertCount, 1, 0, 0);
    }
    else {
        vkCmdDrawIndexed(scope->cmdBuffers[frameIndex], mesh->indCount, 1, 0, 0, 0);
    }

    return ERR_SUCCESS;
}

static ErrorCode __dbc_vkCmdUniformSet(DBCVulkanRenderer* vk, DBCOptWindow* window, DBCRenderCommand* cmd) {
    void* data;
    size_t dataLen;
    strview uboName;
    ssize_t matIndex;

    if (cmd->type == DBC_CMD_UNIFORM_SET) {
        DBCCmdUniformSet* c = (DBCCmdUniformSet*)cmd;

        data = c->data;
        dataLen = c->dataLen;
        uboName = c->uniformName;
        matIndex = c->material;
    }
    else if (cmd->type == DBC_CMD_UNIFORM_SET_INLINE) {
        DBCCmdUniformSetInline* c = (DBCCmdUniformSetInline*)cmd;

        data = c->data;
        dataLen = c->dataLen;
        uboName = c->uniformName;        
        matIndex = c->material;        
    }
    else {
        return ERR_LOGIC_TRAP;
    }

    VkMaterial* mat = dbc_vkGetMaterial(vk->assets, matIndex);
    if (!mat) { return ERR_NO_MATERIAL; }

    if (mat->bufferMapCount == 0) {
        VK_ERROR("Material has no uniforms that can be set");
        return ERR_COMMAND_INVALID;
    }

    VkBufferMapping* bufferMapping = NULL;

    strbuf buf = dbc_strbufStack(2048);

    for(size_t i = 0; i < uboName.len + 1; i++) {
        if (uboName.data[i] == '.' || i == uboName.len) {
            bool found = false;

            if (bufferMapping == NULL) {
                for(size_t j = 0; j < mat->bufferMapCount; j++) {
                    if (dbc_strequalStrbufToStr(&buf, mat->bufferMaps[j].name)) {
                        bufferMapping = &mat->bufferMaps[j];
                        dbc_strbufClear(&buf);
                        found = true;
                        break;
                    }
                }
            }
            else {
                for(size_t j = 0; j < bufferMapping->childCount; j++) {
                    if (dbc_strequalStrbufToStr(&buf, bufferMapping->children[j].name)) {
                        bufferMapping = &bufferMapping->children[j];
                        dbc_strbufClear(&buf);
                        found = true;
                        break;
                    }
                }
            }

            if (!found) {
                VK_ERROR("Uniform path fragment {strbuf*} on path {strview} not found", &buf, uboName);
                return ERR_COMMAND_INVALID;
            }
        }
        else {
            dbc_strbufAppendChar(&buf, uboName.data[i]);
        }
    }

    if (dataLen != bufferMapping->size) {
        VK_ERROR("Tried to set uniform path {strview}, expected size {size_t}, but got {size_t}", uboName, bufferMapping->size, dataLen);
        return ERR_COMMAND_INVALID;
    }

    memcpy((char*)(mat->primaryUBOData) + bufferMapping->offset, data, bufferMapping->size);
    mat->primaryGeneration++;

    return ERR_SUCCESS;
}

static ErrorCode __dbc_vkCmdShaderGLSLCreate(DBCVulkanRenderer* vk, DBCOptWindow* window, DBCCmdGLSLShaderCreate* cmd) {
    if (!dbc_glslToSPIRVCompilerAvailable()) { 
        DBC_WARN("DBC is not built with a GLSL compiler, and was not able to locate one on the system");
        return ERR_BAD_ENVIRON;
    }

    if (cmd->stageCount > DBC_VK_MAX_SHADER_STAGES) {
        return ERR_INVALID_STATE;
    }

    DBCShaderStage spirvstages[DBC_VK_MAX_SHADER_STAGES];

    DBCCmdSpirvShaderCreate spirv = {
        .type = DBC_CMD_SHADER_SPIRV_CREATE,
        .stageCount = cmd->stageCount,
        .stages = spirvstages
    };

    ErrorCode code = ERR_SUCCESS;
    DBCOptSPIRVResult results[DBC_VK_MAX_SHADER_STAGES];
    size_t i = 0;

    for(; i < cmd->stageCount; i++) {
        GLSLStageType glslstage;

        switch(cmd->stages[i].type) {
            case DBC_SHADER_STAGE_VERTEX: glslstage = DBC_GLSL_STAGE_VERTEX; break;
            case DBC_SHADER_STAGE_FRAGMENT: glslstage = DBC_GLSL_STAGE_FRAGMENT; break;
            case DBC_SHADER_STAGE_GEOMETRY: glslstage = DBC_GLSL_STAGE_GEOMETRY; break;
            case DBC_SHADER_STAGE_TESSELLATION_CONTROL: glslstage = DBC_GLSL_STAGE_TESS_CONTROL; break;
            case DBC_SHADER_STAGE_TESSELLATION_EVAL: glslstage = DBC_GLSL_STAGE_TESS_EVAL; break;
            case DBC_SHADER_STAGE_COMPUTE: glslstage = DBC_GLSL_STAGE_COMPUTE; break;
            case DBC_SHADER_STAGE_NONE: 
            default:
                code = ERR_ILLEGAL_PARAMS;
                goto fail;
        }

        if (!(results[i] = dbc_glslCompileToSPIRV(cmd->stages[i].source, glslstage, NULL)).valid) {
            code = results[i].code;
            goto fail;
        }

        spirv.stages[i].type = cmd->stages[i].type;
        spirv.stages[i].code = results[i].value.spirv;
        spirv.stages[i].len = results[i].value.spirvLen;
    }

    code = __dbc_vkCmdShaderCreate(vk, window, &spirv);

fail:
    for(size_t j = 0; j < i; j++) {
        dbc_spirvResultDeinit(&results[j].value);
    }

    if (code == ERR_SUCCESS) {
        cmd->handleOut = spirv.handleOut;
    }
    else {
        cmd->handleOut = -1;
    }

    return code;
}

static ErrorCode __dbc_vkCmdUIDraw(DBCVulkanRenderer* rend, DBCOptWindow* window) {
    if (!window->rootNode) { return ERR_SUCCESS; }

    return ERR_NOT_IMPLEMENTED;
}

ErrorCode dbc_vulkankDispatchCommand(DBCRendererVtable* rend, DBCOptWindow* window, DBCRenderCommand* command) {
    DBCVulkanRenderer* vk = (DBCVulkanRenderer*)rend;

    switch(command->type) {
        case DBC_CMD_SHADER_SPIRV_CREATE:
            return __dbc_vkCmdShaderCreate(vk, window, (DBCCmdSpirvShaderCreate*)command);
        case DBC_CMD_FRAME_BEGIN:
            return __dbc_vkCmdFrameBegin(vk, window);
        case DBC_CMD_FRAME_END:
            return __dbc_vkCmdFrameEnd(vk, window);
        case DBC_CMD_SHADER_DRAW:
            return __dbc_vkCmdDrawShaderDraw(vk, window, (DBCCmdShaderDraw*)command);
        case DBC_CMD_MATERIAL_CREATE:
            return __dbc_vkCmdMatCreate(vk, window, (DBCCmdMaterialCreate*)command);
        case DBC_CMD_MESH_CREATE:
            return __dbc_vkCmdMeshCreate(vk, window, (DBCCmdMeshCreate*)command);
        case DBC_CMD_MESH_DRAW:
            return __dbc_vkCmdMeshDraw(vk, window, (DBCCmdMeshDraw*)command);
        case DBC_CMD_UNIFORM_SET:
        case DBC_CMD_UNIFORM_SET_INLINE:
            return __dbc_vkCmdUniformSet(vk, window, command);
        case DBC_CMD_SHADER_GLSL_CREATE:
            return __dbc_vkCmdShaderGLSLCreate(vk, window, (DBCCmdGLSLShaderCreate*)command);
        case DBC_CMD_UI_DRAW:
            return __dbc_vkCmdUIDraw(vk, window);

        case DBC_CMD_ACK:
            return ERR_SUCCESS;
        default:
            return ERR_COMMAND_UNKNOWN;
    }

    return ERR_UNREACHABLE;
}