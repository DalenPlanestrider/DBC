#include "dbc/render/vulkan/vkstate.h"
#include "dbc/render/vulkan/vksource.h"
#include "dbc/render/vulkan/vksystem.h"
#include "dbc/render/vulkan/vkasset.h"
#include "dbc/math/linalg.h"

typedef struct BufferOffset {
    size_t offset;
    DBCVkDescriptorSetArray* descriptorSet;
    uint32_t poolID;
} BufferOffset;


ErrorCode dbc_makeGlobalDescriptors(DBCVkSystem* system, DBCVkState* state) {
    ErrorCode code = ERR_SUCCESS;
    VkResult result;

    // Compute the number of total frames in flight
    size_t totalMaxFrames = 0;
    for(size_t i = 0; i < system->renderSourceCount; i++) {
        totalMaxFrames += system->renderSources[i].maxFrames;
    }

    if (totalMaxFrames == 0) {
        goto end;
    }

    // Compute the size of the array needed to store the global data for each frame
    size_t alignment = system->physicalDeviceInfo.properties.limits.minUniformBufferOffsetAlignment;
    size_t globalBlockSize = dbc_alignForward(sizeof(DBCVkSetGlobalData), alignment);

    size_t totalGlobalBufferSize = totalMaxFrames * globalBlockSize;


    // Allocate the GPU-side buffer
    DBCVkAllocationInfo allocationInfo = {
        .bufferSize = totalGlobalBufferSize,
        .bufferUsage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
        .memoryLocation = DBCVK_MEMORY_LOCATION_HOST
    };

    try(dbc_vkAllocBuffer(system->gpuAllocator, &allocationInfo, &state->globalRingBuffer)) {
        goto end;
    }


    // Create the required layout for the global set
    VkDescriptorSetLayoutBinding globalLayoutBindings[] = {
        {
            .binding = 0,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .stageFlags = VK_SHADER_STAGE_ALL
        }
    };

    VkDescriptorSetLayoutCreateInfo globalLayoutCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = sizeof(globalLayoutBindings) / sizeof(globalLayoutBindings[0]),
        .pBindings = globalLayoutBindings
    };

    if ((result = vkCreateDescriptorSetLayout(system->device, &globalLayoutCreateInfo, system->cpuAllocator, &state->globalSetLayout))) {
        code = dbc_vkErrToDBCErr(result);
        goto end;
    }

    size_t globalOffset = 0;

    for(size_t i = 0; i < system->renderSourceCount; i++) {
        uint64_t compositeKey;

        DBCVkRenderSource* source = &system->renderSources[i];

        for(size_t j = 0; j < source->maxFrames; j++) {
            BufferOffset bufferOffset = {
                .offset = globalOffset,
                .poolID = UINT32_MAX,
                .descriptorSet = VK_NULL_HANDLE
            };

            VkDescriptorSetAllocateInfo globalSetAllocate = {
                .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
                .descriptorSetCount = 1,
                .pSetLayouts = &state->globalSetLayout,
            };

            DBCVkDescriptorSetArray* descSet = dbc_vkAllocateDescriptors(system, &globalSetAllocate);
            if (!descSet) {
                VK_ERROR(system->vklog, "Failed to allocate global descriptor sets");
                code = ERR_CASCADING;
                goto end;
            }

            bufferOffset.descriptorSet = descSet;

            VkDescriptorBufferInfo globalBufferInfo = {
                .buffer = state->globalRingBuffer.buffer,
                .offset = bufferOffset.offset,
                .range = globalBlockSize
            };

            VkWriteDescriptorSet globalWrite = {
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .descriptorCount = 1,
                .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                .dstBinding = 0,
                .dstSet = bufferOffset.descriptorSet->sets[0],
                .pBufferInfo = &globalBufferInfo
            };

            vkUpdateDescriptorSets(system->device, 1, &globalWrite, 0, NULL);


            compositeKey = DBCVK_GLOBAL_RING_OFFSET_KEY(source->id, j);
            try(dbc_uintMapInsert(&state->globalRingOffsets, compositeKey, &bufferOffset)) {
                goto end;
            }

            globalOffset += globalBlockSize;
        }
    }


end:
    if (code) {
        if (state->globalSetLayout) {
            vkDestroyDescriptorSetLayout(system->device, state->globalSetLayout, system->cpuAllocator);
            state->globalSetLayout = VK_NULL_HANDLE;
        }
    }

    return code;
}

ErrorCode dbc_makePassDescriptorSets(DBCVkSystem* system, DBCVkState* state) {
    ErrorCode code = ERR_SUCCESS;
    VkResult result;

    // Compute the number of total frames in flight
    size_t totalMaxFrames = 0;
    for(size_t i = 0; i < system->renderSourceCount; i++) {
        totalMaxFrames += system->renderSources[i].maxFrames;
    }

    if (totalMaxFrames == 0) {
        goto end;
    }

    // Compute the size of the array needed to store the pass data for each frame
    size_t alignment = system->physicalDeviceInfo.properties.limits.minUniformBufferOffsetAlignment;
    size_t passBlockSize = dbc_alignForward(sizeof(DBCVkSetPassData), alignment);

    size_t totalPassBufferSize = totalMaxFrames * state->maxPasses * passBlockSize;

    DBCVkAllocationInfo allocationInfo = {
        .bufferSize = totalPassBufferSize,
        .bufferUsage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
        .memoryLocation = DBCVK_MEMORY_LOCATION_HOST
    };

    try(dbc_vkAllocBuffer(system->gpuAllocator, &allocationInfo, &state->passRingBuffer)) {
        goto end;
    }


    VkDescriptorSetLayoutBinding passLayoutBindings[] = {
        {
            .binding = 0,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .stageFlags = VK_SHADER_STAGE_ALL
        }
    };

    VkDescriptorSetLayoutCreateInfo passLayoutCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = sizeof(passLayoutBindings) / sizeof(passLayoutBindings[0]),
        .pBindings = passLayoutBindings
    };

    if ((result = vkCreateDescriptorSetLayout(system->device, &passLayoutCreateInfo, system->cpuAllocator, &state->passSetLayout))) {
        code = dbc_vkErrToDBCErr(result);
        goto end;
    }

    size_t passOffset = 0;

    for(size_t i = 0; i < system->renderSourceCount; i++) {
        DBCVkRenderSource* source = &system->renderSources[i];

        for(size_t j = 0; j < source->maxFrames; j++) {

            for(size_t k = 0; k < state->maxPasses; k++) {
                BufferOffset bufferOffset = {
                    .offset = passOffset,
                    .poolID = UINT32_MAX,
                    .descriptorSet = VK_NULL_HANDLE
                };

                VkDescriptorSetAllocateInfo passSetAllocate = {
                    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
                    .descriptorSetCount = 1,
                    .pSetLayouts = &state->passSetLayout,
                };

                DBCVkDescriptorSetArray* descSet = dbc_vkAllocateDescriptors(system, &passSetAllocate);
                if (!descSet) {
                    VK_ERROR(system->vklog, "Failed to allocate pass descriptor sets");
                    code = ERR_CASCADING;
                    goto end;
                }

                bufferOffset.descriptorSet = descSet;

                VkDescriptorBufferInfo passBufferInfo = {
                    .buffer = state->passRingBuffer.buffer,
                    .offset = bufferOffset.offset,
                    .range = passBlockSize
                };

                VkWriteDescriptorSet passWrite = {
                    .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                    .descriptorCount = 1,
                    .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                    .dstBinding = 0,
                    .dstSet = bufferOffset.descriptorSet->sets[0],
                    .pBufferInfo = &passBufferInfo
                };

                vkUpdateDescriptorSets(system->device, 1, &passWrite, 0, NULL);

                uint64_t compositeKey = DBCVK_PASS_RING_OFFSET_KEY(source->id, j, k);
                if ((code = dbc_uintMapInsert(&state->passRingOffsets, compositeKey, &bufferOffset))) {
                    goto end;
                }

                passOffset += passBlockSize;
            }

        }
    }

end:
    return code;
}


ErrorCode dbc_vkStateInit(DBCVkSystem* system, DBCVkState* state) {
    VkResult result;
    ErrorCode code = ERR_SUCCESS;
    DBC_SCRATCH_PUSH();

    memset(state, 0, sizeof(*state));
    state->maxPasses = 8; // TODO: temporarily hardcoded, turn into a builder parameter

    state->startTime = state->lastFrame = dbc_timestamp();
    state->stateStage = DBCVK_STATE_NONE;

    dbc_mat4Identity(state->passData.projection);
    dbc_mat4Identity(state->passData.view);

    state->globalRingOffsets = dbc_uintMapInit(system->base.allocator, BufferOffset);
    state->passRingOffsets = dbc_uintMapInit(system->base.allocator, BufferOffset);


    try(dbc_makeGlobalDescriptors(system, state)) {
        VK_ERROR(system->vklog, "Failed to make global descriptor sets");
        goto end;
    }

    try(dbc_makePassDescriptorSets(system, state)) {
        VK_ERROR(system->vklog, "Failed to make pass descriptor sets");
        goto end;
    }

    if ((code = dbc_vkMapBuffer(system->gpuAllocator, &state->globalRingBuffer, (void**)&state->globalMapping))) {
        goto end;
    }

    if ((code = dbc_vkMapBuffer(system->gpuAllocator, &state->passRingBuffer, (void**)&state->passMapping))) {
        goto end;
    }

    VkDescriptorSetLayoutCreateInfo descLayoutInfo = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
    };

    if ((result = vkCreateDescriptorSetLayout(system->device, &descLayoutInfo, system->cpuAllocator, &state->dummySetLayout))) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(system->vklog, "Failed to create state dummy descriptor set layout: {vkresult} {code}", result, code);
        goto end;
    }

    VkDescriptorSetLayout* layouts = dbc_alloc(dbc_scratchAllocator(), sizeof(VkDescriptorSetLayout) * DBCVK_SHADER_MAX_DESCRIPTOR_SETS);
    for (size_t i = 0; i < DBCVK_SHADER_MAX_DESCRIPTOR_SETS; i++) {
        layouts[i] = state->dummySetLayout;
    }

    VkDescriptorSetAllocateInfo allocateInfo = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorSetCount = DBCVK_SHADER_MAX_DESCRIPTOR_SETS,
        .pSetLayouts = layouts
    };

    state->dummySets = dbc_vkAllocateDescriptors(system, &allocateInfo);
    if (!state->dummySets) {
        VK_ERROR(system->vklog, "Failed to allocate dummy descriptor sets");
        code = ERR_CASCADING;
        goto end;
    }

end:
    DBC_SCRATCH_POP();
    if (code) { dbc_vkStateDeinit(system, state); }
    return code;
}

void dbc_vkStateDeinit(DBCVkSystem* system, DBCVkState* state) {
    dbc_vkFreeDescriptors(system, state->dummySets);
    state->dummySets = NULL;

    if (state->dummySetLayout) {
        vkDestroyDescriptorSetLayout(system->device, state->dummySetLayout, system->cpuAllocator);
    }

    if (state->passMapping) {
        dbc_vkUnmapBuffer(system->gpuAllocator, &state->passRingBuffer);
    }

    if (state->globalMapping) {
        dbc_vkUnmapBuffer(system->gpuAllocator, &state->globalRingBuffer);
    }

    foreach(BufferOffset*, globalOffset, &state->globalRingOffsets) {
        dbc_vkFreeDescriptors(system, globalOffset->descriptorSet);
    }

    foreach(BufferOffset*, passOffset, &state->passRingOffsets) {
        dbc_vkFreeDescriptors(system, passOffset->descriptorSet);
    }

    if (state->globalSetLayout != VK_NULL_HANDLE) {
        vkDestroyDescriptorSetLayout(system->device, state->globalSetLayout, system->cpuAllocator);
    }

    if (state->passSetLayout != VK_NULL_HANDLE) {
        vkDestroyDescriptorSetLayout(system->device, state->passSetLayout, system->cpuAllocator);
    }

    dbc_vkFreeBuffer(system->gpuAllocator, &state->passRingBuffer);
    dbc_vkFreeBuffer(system->gpuAllocator, &state->globalRingBuffer);

    dbc_uintMapDeinit(&state->passRingOffsets);
    dbc_uintMapDeinit(&state->globalRingOffsets);

    memset(state, 0, sizeof(*state));
}


ErrorCode dbc_vkStateBeginFrame(DBCVkSystem* system, DBCVkState* state, const DBCVkRenderSource* source) {
    if (state->stateStage != DBCVK_STATE_NONE) {
        VK_ERROR(system->vklog, "Illegal frame beginning, not outside of a frame");
        return ERR_INVALID_STATE;
    }

    Timestamp now = dbc_timestamp();
    Duration appRunTime = now - state->startTime;
    Duration frameTime = now - state->lastFrame;

    state->globalData = (DBCVkSetGlobalData){
        .time = (float)dbc_durationNanosToSeconds(appRunTime),
        .delta = (float)dbc_durationNanosToSeconds(frameTime),
        .frame = state->globalData.frame + 1,
    };

    uint64_t compositeKey = DBCVK_GLOBAL_RING_OFFSET_KEY(source->id, source->curFrame);
    BufferOffset* offset = dbc_uintMapAt(&state->globalRingOffsets, compositeKey);

    DBC_ASSERT(offset, "Invalid buffer offset on frame start");

    memcpy(state->globalMapping + offset->offset, &state->globalData, sizeof(state->globalData));

    state->lastFrame = now;
    state->stateStage = DBCVK_STATE_FRAME;

    return ERR_SUCCESS;
}



ErrorCode dbc_vkStateBeginPass(DBCVkSystem* system, DBCVkState* state, const DBCVkRenderSource* source, uint32_t drawTo) {
    if (state->stateStage != DBCVK_STATE_FRAME) {
        VK_ERROR(system->vklog, "Illegal pass beginning, not inside of a frame");
        return ERR_INVALID_STATE;
    }

    if (state->passIndex >= state->maxPasses) {
        VK_ERROR(system->vklog, "More passes than allowed");
        return ERR_INSUFFICIENT_SPACE;
    }

    state->passData.drawingTo = drawTo;
    state->passData.attachmentFlags = source->attachmentFlags;
    state->passData.resolution[0] = (float)source->extent.height;
    state->passData.resolution[1] = (float)source->extent.width;
    state->passData.resolution[2] = source->depth;

    dbc_mat4Screenspace(
        state->passData.screenspace,
        (float)source->extent.width,
        (float)source->extent.height,
        source->depth
    );

    dbc_mat4VulkanDepthCorrection(state->passData.screenspace);

    state->currentSource = source;

    uint64_t compositeKey = DBCVK_PASS_RING_OFFSET_KEY(source->id, source->curFrame, state->passIndex);
    BufferOffset* offset = dbc_uintMapAt(&state->passRingOffsets, compositeKey);

    DBC_ASSERT(offset, "Invalid buffer offset on pass start");

    memcpy(state->passMapping + offset->offset, &state->passData, sizeof(state->passData));

    dbc_mat4Mul(state->viewProjection, state->passData.projection, state->passData.view);

    state->stateStage = DBCVK_STATE_PASS;
    return ERR_SUCCESS;
}

ErrorCode dbc_vkStateEndPass(DBCVkSystem* system, DBCVkState* state, const DBCVkRenderSource* source) {
    if (state->stateStage != DBCVK_STATE_PASS) {
        VK_ERROR(system->vklog, "Illegal pass end, not inside of a pass");
        return ERR_INVALID_STATE;
    }

    state->material = DBC_INVALID_RESOURCE;
    state->shader = DBC_INVALID_RESOURCE;
    state->mesh = DBC_INVALID_RESOURCE;
    state->passIndex++;

    for(size_t i = 0; i < sizeof(state->textures) / sizeof(state->textures[0]); i++) { state->textures[i] = DBC_INVALID_RESOURCE; }

    state->stateStage = DBCVK_STATE_FRAME;
    return ERR_SUCCESS;
}

ErrorCode dbc_vkStateEndFrame(DBCVkSystem* system, DBCVkState* state) {
    if (state->stateStage != DBCVK_STATE_FRAME) {
        VK_ERROR(system->vklog, "Illegal frame end, inside of a pass or not inside a frame");
        return ERR_INVALID_STATE;
    }

    state->passIndex = 0;

    state->stateStage = DBCVK_STATE_NONE;
    return ERR_SUCCESS;
}


static ErrorCode dbc_vkStateBindShader(DBCVkSystem* system, DBCVkState* state, const DBCVkRenderSource* source, DBCVkShader* shader) {
    ErrorCode code = ERR_SUCCESS;;

    DBCVkFramebuffer* fb = dbc_vkSourceCurrentFrame(source);

    vkCmdBindPipeline(fb->commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, shader->pipeline);
    fb->state.shader = shader->handle;

    if (shader->descriptorSets[DBCVK_SHADER_GLOBAL_SET_INDEX].type == DBCVK_SHADER_LOCATION_SET) {
        uint64_t globalCompositeKey = DBCVK_GLOBAL_RING_OFFSET_KEY(source->id, source->curFrame);
        BufferOffset* globalOffset = dbc_uintMapAt(&state->globalRingOffsets, globalCompositeKey);

        DBC_ASSERT(globalOffset, "Invalid buffer offset on frame start");
        DBC_ASSERT(globalOffset->descriptorSet->setCount == 1, "Invalid descriptor set count on global set")

        vkCmdBindDescriptorSets(fb->commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            shader->layout,
            DBCVK_SHADER_GLOBAL_SET_INDEX,
            1,
            globalOffset->descriptorSet->sets,
            0,
            NULL
        );
    }
    else {
        vkCmdBindDescriptorSets(fb->commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            shader->layout,
            DBCVK_SHADER_GLOBAL_SET_INDEX,
            1,
            &state->dummySets->sets[DBCVK_SHADER_GLOBAL_SET_INDEX],
            0,
            NULL
        );
    }

    if (shader->descriptorSets[DBCVK_SHADER_PASS_SET_INDEX].type == DBCVK_SHADER_LOCATION_SET) {
        uint64_t passCompositeKey = DBCVK_PASS_RING_OFFSET_KEY(source->id, source->curFrame, state->passIndex);
        BufferOffset* passOfset = dbc_uintMapAt(&state->passRingOffsets, passCompositeKey);

        DBC_ASSERT(passOfset, "Invalid buffer offset on frame start");

        vkCmdBindDescriptorSets(fb->commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            shader->layout,
            DBCVK_SHADER_PASS_SET_INDEX,
            passOfset->descriptorSet->setCount,
            passOfset->descriptorSet->sets,
            0,
            NULL
        );
    }
    else {
        vkCmdBindDescriptorSets(fb->commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            shader->layout,
            DBCVK_SHADER_PASS_SET_INDEX,
            1,
            &state->dummySets->sets[DBCVK_SHADER_PASS_SET_INDEX],
            0,
            NULL
        );
    }


    if (shader->descriptorSets[DBCVK_SHADER_MATERIAL_SET_INDEX].type != DBCVK_SHADER_LOCATION_SET) {
        vkCmdBindDescriptorSets(fb->commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            shader->layout,
            DBCVK_SHADER_MATERIAL_SET_INDEX,
            1,
            &state->dummySets->sets[DBCVK_SHADER_MATERIAL_SET_INDEX],
            0,
            NULL
        );
    }

    state->shader = shader->handle;
    return code;
}

ErrorCode dbc_vkStateBindMaterial(DBCVkSystem* system, DBCVkState* state, const DBCVkRenderSource* source, DBCResourceHandle mat) {
    if (source != state->currentSource) {
        VK_ERROR(system->vklog, "Illegal material bind to a source that isn't in use by the current pass");
        return ERR_INVALID_STATE;
    }

    if (mat == DBC_INVALID_RESOURCE) {
        VK_ERROR(system->vklog, "No material to bind");
        return ERR_ILLEGAL_PARAMS;
    }

    if (state->material == mat) { return ERR_SUCCESS; }

    ErrorCode code = ERR_SUCCESS;

    DBCVkFramebuffer* fb = dbc_vkSourceCurrentFrame(source);

    if (fb->state.material == mat) { return ERR_SUCCESS; }

    DBCVkMaterial* material = dbc_vkResourceGet(system,  mat);
    if (!material) {
        VK_ERROR(system->vklog, "No such material: {uint32_t}", mat);
        code = ERR_NO_MATERIAL;
        goto end;
    }

    DBCVkShader* shader = dbc_vkResourceGet(system, material->shader);
    if (!shader) {
        VK_ERROR(system->vklog, "No such shader: {uint32_t} (for material {uint32_t})", material->shader, mat);
        code = ERR_NO_SHADER;
        goto end;
    }

    if (fb->state.shader != material->shader) {
        try(dbc_vkStateBindShader(system, state, source, shader)) {
            VK_ERROR(system->vklog, "Failed to bind shader {uint32_t} [{char*}]: {code}", shader->handle, shader->assetTag, code);
            goto end;
        }
    }

    for(size_t i = 0; i < DBCVK_MATERIAL_MAX_TEXTURES; i++) {
        if (material->textures[i] == DBC_INVALID_RESOURCE) { continue; }
    }

    //if (shader->descriptorSets[DBCVK_SHADER_MATERIAL_SET_INDEX].type == DBCVK_SHADER_LOCATION_SET) {
    if (shader->interface & DBCVK_SHADER_INTERFACE_MATERIAL_UBO) {
        uint64_t compositeKey = DBCVK_MATERIAL_FRAME_COMPOSITE_KEY(source->id, source->curFrame);
        DBCVkUBOBinding* uboBinding = dbc_uintMapAt(&material->offsets, compositeKey);
        if (!uboBinding) {
            code = ERR_LOGIC_TRAP;
            VK_ERROR(system->vklog, "No offset metadata for this material/source/frame: {uint32_t}, {uint32_t}, {uint32_t}", mat, source->id, source->curFrame);
            goto end;
        }

        if (uboBinding->generation != material->materialUBOGeneration) {
            if (system->transferBuffer.allocation.size < material->materialUBOSize) {
                if ((code = dbc_vkResizeTransferBuffer(system, material->materialUBOSize))) {
                    VK_ERROR(system->vklog, "Failed to resize transfer buffer: {code}", code);
                    goto end;
                }
            }

            if ((code = dbc_vkUploadBufferData(system->gpuAllocator, &system->transferBuffer, material->materialUBOBuffer, material->materialUBOSize, 0))) {
                VK_ERROR(system->vklog, "Failed to upload to transfer buffer: {code}", code);
                goto end;
            }

            DBCVkBufferTransfer transfer = {
                .source = &system->transferBuffer,
                .dst = &material->primaryBuffer,
                .srcOffset = 0,
                .dstOffset = uboBinding->offset,
                .size = material->materialUBOSize
            };

            if ((code = dbc_vkBufferTransfer(system, &transfer))) {
                VK_ERROR(system->vklog, "Failed to execute transfer from transfer buffer to material UBO buffer: {code}", code);
                goto end;
            }

            uboBinding->generation = material->materialUBOGeneration;
        }

        vkCmdBindDescriptorSets(fb->commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            shader->layout,
            DBCVK_SHADER_MATERIAL_SET_INDEX,
            uboBinding->descriptorSet->setCount,
            uboBinding->descriptorSet->sets,
            0,
            NULL
        );
    }


    fb->state.material = mat;
    fb->state.mesh = DBC_INVALID_RESOURCE;

end:
    return code;
}


ErrorCode dbc_vkStateBindFontTexture(DBCVkSystem* system, DBCVkState* state, const DBCVkRenderSource* source, DBCResourceHandle font) {
    if (state->textures[0] == font) { return ERR_SUCCESS; }
    if (state->shader == DBC_INVALID_RESOURCE) {
        VK_ERROR(system->vklog, "Tried to bind a font texture while no shader is bound");
        return ERR_LOGIC_TRAP;
    }

    if (state->currentSource != source) {
        VK_ERROR(system->vklog, "Illegal font texture binding to a source other than the active source");
        return ERR_INVALID_STATE;
    }

    ErrorCode code = ERR_SUCCESS;

    DBCVkFramebuffer* fb = dbc_vkSourceCurrentFrame(source);

    DBCVkFont* vkfont = dbc_vkResourceGet(system, font);
    if (!vkfont) {
        code = ERR_NO_FONT;
        VK_ERROR(system->vklog, "No font found at {uint32_t} while binding font texture", font);
        goto end;
    }

    DBCVkShader* shader = dbc_vkResourceGet(system, state->shader);
    if (!shader) {
        VK_ERROR(system->vklog, "No shader found at {uint32_t} while binding font texture", state->shader);
        code = ERR_NO_SHADER;
        goto end;
    }

    vkCmdBindDescriptorSets(
        fb->commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        shader->layout,
        2,
        vkfont->descriptorSet->setCount,
        vkfont->descriptorSet->sets,
        0,
        NULL
    );

    for(size_t i = 0; i < DBCVK_MATERIAL_MAX_TEXTURES; i++) { state->textures[i] = DBC_INVALID_RESOURCE; }

    state->textures[0] = font;
    state->textureFlags = 1;
end:
    return code;
}


static ErrorCode __dbc_vkStateRealbindMesh(DBCVkSystem* system, DBCVkState* state, const DBCVkRenderSource* source, const DBCVkMesh* mesh) {
    if (state->currentSource != source) {
        VK_ERROR(system->vklog, "Illegal mesh binding to a source other than the active source");
        return ERR_INVALID_STATE;
    }

    if (state->stateStage != DBCVK_STATE_PASS) {
        VK_ERROR(system->vklog, "Illegal mesh binding, not in a render pass");
        return ERR_INVALID_STATE;
    }

    DBCVkFramebuffer* fb = dbc_vkSourceCurrentFrame(source);

    VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(fb->commandBuffer, 0, 1, &mesh->vertexBuffer.buffer, &offset);
    vkCmdBindIndexBuffer(fb->commandBuffer, mesh->indexBuffer.buffer, offset, VK_INDEX_TYPE_UINT32);

    return ERR_SUCCESS;
}

ErrorCode dbc_vkStateBindMesh(DBCVkSystem* system, DBCVkState* state, const DBCVkRenderSource* source, DBCResourceHandle mesh) {
    if (state->mesh == mesh) {
        return ERR_SUCCESS;
    }

    DBCVkMesh* meshData = dbc_vkResourceGet(system, mesh);
    if (!meshData) {
        return ERR_NO_MESH;
    }

    ErrorCode code;
    try(__dbc_vkStateRealbindMesh(system, state, source, meshData)) {
        return code;
    }

    state->mesh = mesh;

    return ERR_SUCCESS;
}


ErrorCode dbc_vkStateBindMeshDirect(DBCVkSystem* system, DBCVkState* state, const DBCVkRenderSource* source, const DBCVkMesh* mesh) {
    state->mesh = DBC_INVALID_RESOURCE;
    return __dbc_vkStateRealbindMesh(system, state, source, mesh);
}

ErrorCode dbc_vkStateUpdateView(DBCVkSystem* system, DBCVkState* state, const mat4 view) {
    if (state->stateStage == DBCVK_STATE_PASS) {
        VK_ERROR(system->vklog, "Illegal view update, already inside a pass");
        return ERR_INVALID_STATE;
    }

    dbc_mat4Dup(state->passData.view, view);
    return ERR_SUCCESS;
}

ErrorCode dbc_vkStateUpdateProjection(DBCVkSystem* system, DBCVkState* state, const mat4 projection) {
    if (state->stateStage == DBCVK_STATE_PASS) {
        VK_ERROR(system->vklog, "Illegal projection update, already inside a pass");
        return ERR_INVALID_STATE;
    }

    dbc_mat4Dup(state->passData.projection, projection);
    return ERR_SUCCESS;
}
