#define DBC_LOG_DEFAULT_PRINTERS 1
#include "dbc/render/vulkan/l0_util.h"
#include "dbc/render/vulkan/l4_asset.h"
#include "dbc/render/vulkan/spirv_reflect.h"







VkOptAssets dbc_vkAssetsInit(DBCAllocator* allocator) {
    VkAssets* assets = dbc_alloc(allocator, sizeof(VkAssets));
    if (!assets) { return (VkOptAssets){ .code = ERR_ALLOC_FAIL }; }
    
    memset(assets, 0, sizeof(*assets));

    assets->allocator = allocator;

    assets->shaders = dbc_stableSparseArrayInit(VkShader, allocator);
    assets->textures = dbc_stableSparseArrayInit(VkTexture, allocator);
    assets->materials = dbc_stableSparseArrayInit(VkMaterial, allocator);
    assets->meshes = dbc_stableSparseArrayInit(VkMesh, allocator);

    return (VkOptAssets){
        .valid = true,
        .code = ERR_SUCCESS,
        .assets = assets
    };
}

void dbc_vkAssetsDeinit(DBCVulkanRenderer* vk, VkAssets* assets) {
    if (!assets) { return; }

    // TODO: destroy the assets

    for(ssize_t i = 0; i < assets->shaders.objCount; i++) {
        VkShader* shadPtr = (VkShader*)&assets->shaders.objects;
        dbc_vkShaderDeinit(vk, &shadPtr[i]);
    }

    dbc_stableSparseArrayDeinit(&assets->shaders);
    dbc_stableSparseArrayDeinit(&assets->textures);
    dbc_stableSparseArrayDeinit(&assets->materials);
    dbc_stableSparseArrayDeinit(&assets->meshes);

    dbc_free(assets->allocator, assets);
}

VkShader* dbc_vkGetShader(VkAssets* assets, ssize_t id){
    if (id < 1) { return NULL; }
    return dbc_stableSparseArrayAt(&assets->shaders, id - 1);
}

VkTexture* dbc_vkGetTexture(VkAssets* assets, ssize_t id) {
    if (id < 1) { return NULL; }
    return dbc_stableSparseArrayAt(&assets->textures, id - 1);
}

VkMaterial* dbc_vkGetMaterial(VkAssets* assets, ssize_t id) {
    if (id < 1) { return NULL; }
    return dbc_stableSparseArrayAt(&assets->materials, id - 1);
}

ssize_t dbc_vkAddShader(VkAssets* assets, VkShader* shader) {
    return dbc_stableSparseArrayInsert(&assets->shaders, shader) + 1;
}

ssize_t dbc_vkAddTexture(VkAssets* assets, VkTexture* texture) {
    return dbc_stableSparseArrayInsert(&assets->textures, texture) + 1;
}

ssize_t dbc_vkAddMaterial(VkAssets* assets, VkMaterial* material) {
    return dbc_stableSparseArrayInsert(&assets->materials, material) + 1;
}


static ErrorCode __dbc_vkUtilShaderReflect(DBCVulkanRenderer* vk, VkShader* shader, DBCShaderStage* stages, size_t stageCount) {
    SpvReflectShaderModule reflections[DBC_VK_MAX_SHADER_STAGES] = {0};
    bool reflectionInits[DBC_VK_MAX_SHADER_STAGES] = {0};

    ErrorCode code = ERR_SUCCESS;
    SpvReflectResult result;

    for(size_t i = 0; i < stageCount; i++) {
        if ((result = spvReflectCreateShaderModule(stages[i].len, stages[i].code, &reflections[i])) != SPV_REFLECT_RESULT_SUCCESS) {
            VK_ERROR("Failed to reflect shader stage {char*}", dbc_vkUtilStageNameString(dbc_vkUtilDBCStageToVkStage(stages[i].type)));
            goto fail;
        }

        reflectionInits[i] = true;
    }

    // Get the vertex stage's inputs
    for(size_t i = 0; i < stageCount; i++) {
        if (stages[i].type == DBC_SHADER_STAGE_VERTEX) {
            uint32_t stageInputCount = 0;
            uint32_t offset = 0;
            
            if ((result = spvReflectEnumerateInputVariables(&reflections[i], &stageInputCount, NULL)) != SPV_REFLECT_RESULT_SUCCESS) {
                VK_ERROR("Failed to enumate input variables");
            }

            SpvReflectInterfaceVariable** interfaceVars = dbc_alloc(vk->tAlloc, stageInputCount * sizeof(SpvReflectInterfaceVariable*));

            if ((result = spvReflectEnumerateInputVariables(&reflections[i], &stageInputCount, interfaceVars)) != SPV_REFLECT_RESULT_SUCCESS) {
                VK_ERROR("Failed to enumate input variables");
            }

            size_t inputBytes = stageInputCount * sizeof(*shader->inputs);
            shader->inputs = dbc_alloc(shader->allocator, inputBytes);

            if (!inputBytes) {
                VK_ERROR("Failed to allocate shader input accounting array");
                break;
            }

            memset(shader->inputs, 0, inputBytes);

            for(size_t i = 0; i < stageInputCount; i++) {
                shader->inputs[i].name = dbc_strdupCstr(shader->allocator, interfaceVars[i]->name);
                shader->inputs[i].location = interfaceVars[i]->location;
                shader->inputs[i].format = (VkFormat)interfaceVars[i]->format;
                shader->inputs[i].offset = offset;

                size_t thisFieldSize = dbc_vkUtilInputVarTypeSize(interfaceVars[i]->format);
                if (thisFieldSize == 0) {
                    VK_ERROR("Failed to compute offset of shader field {str*}", shader->inputs[i].name);
                }
                offset += thisFieldSize;
            }

            shader->vertexStride = offset;
            shader->inputCount = stageInputCount;
        }
    }

    shader->stageCount = stageCount;

    size_t stageBytes = stageCount * sizeof(*shader->stages);
    shader->stages = dbc_alloc(shader->allocator, stageBytes);
    memset(shader->stages, 0, stageBytes);

    // Get the uniforms
    for(size_t i = 0; i < stageCount; i++) {
        uint32_t stageBindingCount = 0;
        uint32_t stageTotalBindings = 0;

        shader->stages[i].stageType = stages[i].type;

        if ((result = spvReflectEnumerateDescriptorSets(&reflections[i], &stageBindingCount, NULL)) != SPV_REFLECT_RESULT_SUCCESS) {
            VK_ERROR("Failed to enumerate stage {size_t} uniforms", i);
            continue;
        }

        if (stageBindingCount == 0) {
            continue;
        }

        SpvReflectDescriptorSet** bindingVars = dbc_alloc(vk->tAlloc, stageBindingCount * sizeof(SpvReflectDescriptorSet*));
        
        if ((result = spvReflectEnumerateDescriptorSets(&reflections[i], &stageBindingCount, bindingVars)) != SPV_REFLECT_RESULT_SUCCESS) {
            VK_ERROR("Failed to enumerate stage {size_t} uniforms", i);
            continue;
        }

        // First, loop over all the descriptor sets to get the real total number of bindings
        for(size_t j = 0; j < stageBindingCount; j++) {
            stageTotalBindings += bindingVars[j]->binding_count;
        }

        shader->stages[i].bindingCount = stageTotalBindings;
        shader->totalBindingCount += stageTotalBindings;

        size_t bindingBytes = stageTotalBindings * sizeof(*shader->stages[i].bindings);
        shader->stages[i].bindings = dbc_alloc(shader->allocator, bindingBytes);

        if (!shader->stages[i].bindings) {
            VK_ERROR("Failed to allocate shader binding accounting array");
            continue;
        }

        memset(shader->stages[i].bindings, 0, bindingBytes);

        size_t bindingIndex = 0;

        for(size_t j = 0; j < stageBindingCount; j++) {
            SpvReflectDescriptorSet* descSet = bindingVars[j];


            for(size_t k = 0; k < descSet->binding_count; k++) {
                SpvReflectDescriptorBinding* vkBinding = descSet->bindings[k];
                VkShaderBinding* dbcBinding = &shader->stages[i].bindings[bindingIndex];

                memset(dbcBinding, 0, sizeof(*dbcBinding));

                dbcBinding->name = dbc_strdupCstr(shader->allocator, vkBinding->name);
                dbcBinding->uniformCount = vkBinding->block.member_count;
                dbcBinding->uniforms = dbc_alloc(shader->allocator, dbcBinding->uniformCount * sizeof(*dbcBinding->uniforms));
                dbcBinding->binding = vkBinding->binding;

                for(size_t l = 0; l < vkBinding->block.member_count; l++) {
                    SpvReflectBlockVariable* vkUniform = &vkBinding->block.members[l];
                    VkShaderUniform* dbcUniform = &dbcBinding->uniforms[l];

                    dbcUniform->name = dbc_strdupCstr(shader->allocator, vkUniform->name);
                    dbcUniform->offset = vkUniform->offset;
                    dbcUniform->size = vkUniform->size;

                    dbcBinding->size += dbcUniform->size;
                }

                for(size_t l = 0; l < bindingIndex; l++) {
                    dbcBinding->offset += shader->stages[i].bindings[l].size;
                }

                bindingIndex++;
            }
        }
    }

    
    if (shader->totalBindingCount > 1) {
        VK_WARN("Multi-binding still experimental. If you have issues, try using one binding.");
    }


    // Compute the the total size required for this shader's UBO
    for(size_t i = 0; i < shader->stageCount; i++) {
        VkShaderStageInfo* stage = &shader->stages[i];

        for(size_t j = 0; j < stage->bindingCount; j++) {
            VkShaderBinding* binding = &stage->bindings[j];

            shader->totalUBOSize += binding->size;
        }
    }

    dbc_allocatorReset(vk->tAlloc);

    VK_VERBOSE("{vkshader}", shader);

    return ERR_SUCCESS;

fail:
    for(size_t i = 0; i < DBC_VK_MAX_SHADER_STAGES; i++) {
        if (reflectionInits[i]) {
            spvReflectDestroyShaderModule(&reflections[i]);
        }
    }

    dbc_allocatorReset(vk->tAlloc);

    return code;
}

static void __dbc_vkUtilShaderDestroyReflectInfo(VkShader* shader) {
    for(size_t i = 0; i < shader->inputCount; i++) {
        dbc_free(shader->allocator, shader->inputs[i].name);
    }

    dbc_free(shader->allocator, shader->inputs);

    for(size_t i = 0; i < shader->stageCount; i++) {
        VkShaderStageInfo* stage = &shader->stages[i];

        for(size_t j = 0; j < stage->bindingCount; j++) {
            VkShaderBinding* binding = &stage->bindings[j];

            dbc_free(shader->allocator, binding->name);

            for(size_t k = 0; k < binding->uniformCount; k++) {
                dbc_free(shader->allocator, binding->uniforms[k].name);
            }

            dbc_free(shader->allocator, binding->uniforms);
        }

        dbc_free(shader->allocator, stage->bindings);
    }

    dbc_free(shader->allocator, shader->stages);
}


VkOptShader dbc_vkShaderInit(DBCVulkanRenderer* vk, DBCShaderStage* shaderStages, size_t stageCount) {
    PARAM_CHECK(shaderStages && stageCount > 0,
        return (VkOptShader){ .code = ERR_ILLEGAL_PARAMS };
    )
    
    PARAM_CHECK(stageCount <= DBC_VK_MAX_SHADER_STAGES,
        return (VkOptShader){ .code = ERR_INSUFFICIENT_SPACE};
    )

    VkShader shader = {
        .allocator = vk->pAlloc
    };

    VkShaderModule modules[DBC_VK_MAX_SHADER_STAGES] = {0};
    VkPipelineShaderStageCreateInfo stageInfos[DBC_VK_MAX_SHADER_STAGES] = {0};

    ErrorCode code = ERR_SUCCESS;
    VkResult result = VK_SUCCESS;

    SpvReflectShaderModule* vertReflect = NULL;

    uint64_t stageField = 0;

    for(size_t i = 0; i < stageCount; i++) {
        VkShaderStageFlagBits stage = dbc_vkUtilDBCStageToVkStage(shaderStages[i].type);

        if (stageField & stage) {
            VK_ERROR("Double definition of shader stage: {char*}", dbc_vkUtilStageNameString(stage));
            code = ERR_ILLEGAL_PARAMS;
            goto fail;
        }

        stageField |= stage;

        VkShaderModuleCreateInfo moduleCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
            .codeSize = shaderStages[i].len,
            .pCode = shaderStages[i].code
        };
     
        if ((result = vkCreateShaderModule(vk->device, &moduleCreateInfo, vk->vkCPUAlloc, &modules[i])) != VK_SUCCESS) {
            VK_ERROR("Failed to create shader module {char*}: {vkresult}", dbc_vkUtilStageNameString(stage), result);
            code = ERR_SYSCALL_FAIL;
            goto fail;
        }

        stageInfos[i] = (VkPipelineShaderStageCreateInfo){
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = stage,
            .module = modules[i],
            .pName = "main"
        };
    }

    if ((code = __dbc_vkUtilShaderReflect(vk, &shader, shaderStages, stageCount)) != ERR_SUCCESS) {
        goto fail;
    }

    VkDynamicState dynStates[] = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR
    };

    VkPipelineDynamicStateCreateInfo dynStateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
        .dynamicStateCount = sizeof(dynStates) / sizeof(dynStates[0]),
        .pDynamicStates = dynStates
    };

    VkVertexInputBindingDescription bindingDescription = {
        .binding = 0,
        .stride = shader.vertexStride,
        .inputRate = VK_VERTEX_INPUT_RATE_VERTEX
    };

    VkVertexInputAttributeDescription* attributes = NULL;

    if (shader.inputCount > 0) {
        attributes = dbc_alloc(vk->tAlloc, shader.inputCount * sizeof(VkVertexInputAttributeDescription));
        if (!attributes) {
            VK_ERROR("Failed to allocate temporary VertexInputAttributeDescriptions");
            code = ERR_ALLOC_FAIL;
            goto fail;
        }

        for(uint32_t i = 0; i < shader.inputCount; i++) {
            attributes[i].binding = 0;
            attributes[i].location = shader.inputs[i].location;
            attributes[i].offset = shader.inputs[i].offset;
            attributes[i].format = shader.inputs[i].format;
        }
    }

    if (shader.totalBindingCount > 0) {
        VkDescriptorSetLayoutBinding* bindings = dbc_alloc(vk->tAlloc, shader.totalBindingCount * sizeof(VkDescriptorSetLayoutBinding));
        if (!bindings) {
            VK_ERROR("Failed to allocate temporary VkDescriptorSetLayoutBindings");
            code = ERR_ALLOC_FAIL;
            goto fail;
        }

        uint32_t writeIndex = 0;

        for (size_t i = 0; i < shader.stageCount; i++) {
            for(size_t j = 0; j < shader.stages[i].bindingCount; j++) {
                bindings[writeIndex] = (VkDescriptorSetLayoutBinding){
                    .binding = writeIndex,
                    .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                    .descriptorCount = 1,
                    .stageFlags = dbc_vkUtilDBCStageToVkStage(shader.stages[i].stageType)
                };
            }
        }

        VkDescriptorSetLayoutCreateInfo layoutInfo = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
            .bindingCount = shader.totalBindingCount,
            .pBindings = bindings
        };

        if ((result = vkCreateDescriptorSetLayout(vk->device, &layoutInfo, vk->vkCPUAlloc, &shader.descriptorSetLayout)) != VK_SUCCESS) {
            VK_ERROR("Failed to create descriptor set layout");
            code = ERR_SYSCALL_FAIL;
            goto fail;
        }
    }

    VkPipelineVertexInputStateCreateInfo vertexInputInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexAttributeDescriptionCount = shader.inputCount, 
        .vertexBindingDescriptionCount = shader.inputCount > 0 ? 1 : 0,
        .pVertexAttributeDescriptions = attributes,
        .pVertexBindingDescriptions = &bindingDescription
    };

    VkPipelineInputAssemblyStateCreateInfo inputAssembly = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
        .primitiveRestartEnable = VK_FALSE
    };

    VkPipelineViewportStateCreateInfo viewportState = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1,
        .scissorCount = 1
    };

    // Note, controls rasterization. Could clamp the depth buffer (good for shadows, requires gpu feature)
    // or enable wireframe here (also requires gpu feature), culling, etc
    VkPipelineRasterizationStateCreateInfo rasterizer = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .depthClampEnable = VK_FALSE,
        .polygonMode = VK_POLYGON_MODE_FILL,
        .lineWidth = 1.0f,

        #if VK_NO_CULL
        .cullMode = VK_CULL_MODE_NONE,
        #else
        .cullMode = VK_CULL_MODE_BACK_BIT,
        #endif 
        
        .depthBiasEnable = VK_FALSE,

        #if VK_FLIP_VIEWPORT || VK_INVERT_Y_AXIS
        .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
        #else
        .frontFace = VK_FRONT_FACE_CLOCKWISE,
        #endif
    };

    VkPipelineMultisampleStateCreateInfo mutisampling = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .sampleShadingEnable = VK_FALSE,
        .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
    };

    VkPipelineColorBlendAttachmentState colorBlendAttachment = {
        .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
        .blendEnable = VK_TRUE,
        .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
        .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
        .colorBlendOp = VK_BLEND_OP_ADD,
        .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
        .dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
        .alphaBlendOp = VK_BLEND_OP_ADD
    };

    VkPipelineColorBlendStateCreateInfo colorBlend = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .logicOpEnable = VK_FALSE,
        .logicOp = VK_LOGIC_OP_COPY,
        .attachmentCount = 1,
        .pAttachments = &colorBlendAttachment
    };

    VkPipelineLayoutCreateInfo pipelineLayoutInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = shader.totalBindingCount > 0 ? 1 : 0,
        .pSetLayouts = &shader.descriptorSetLayout
    };


    if ((result = vkCreatePipelineLayout(vk->device, &pipelineLayoutInfo, vk->vkCPUAlloc, &shader.layout)) != VK_SUCCESS) {
        VK_ERROR("Failed to create pipeline layout: {vkresult}", result);
        code = ERR_SYSCALL_FAIL;
        goto fail;
    }

    VkGraphicsPipelineCreateInfo pipelineInfo = {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .stageCount = stageCount,
        .pStages = stageInfos,
        .pVertexInputState = &vertexInputInfo,
        .pInputAssemblyState = &inputAssembly,
        .pViewportState = &viewportState,
        .pRasterizationState = &rasterizer,
        .pMultisampleState = &mutisampling,
        .pColorBlendState = &colorBlend,
        .pDynamicState = &dynStateInfo,
        .layout = shader.layout,
        .renderPass = vk->renderPass,
        .subpass = 0
    };


    if ((result = vkCreateGraphicsPipelines(vk->device, VK_NULL_HANDLE, 1, &pipelineInfo, vk->vkCPUAlloc, &shader.pipeline)) != VK_SUCCESS) {
        VK_ERROR("Failed to create pipeline: {vkresult}", result);
        code = ERR_SYSCALL_FAIL;
        goto fail;
    }

    for(size_t i = 0; i < stageCount; i++) {
        if (modules[i] != VK_NULL_HANDLE) {
            vkDestroyShaderModule(vk->device, modules[i], vk->vkCPUAlloc);
        }
    }

    dbc_allocatorReset(vk->tAlloc);

    return (VkOptShader){
        .valid = true,
        .code = ERR_SUCCESS,
        .shader = shader,
    };

fail:
    dbc_allocatorReset(vk->tAlloc);
    dbc_vkShaderDeinit(vk, &shader);

    for(size_t i = 0; i < stageCount; i++) {
        if (modules[i] != VK_NULL_HANDLE) {
            vkDestroyShaderModule(vk->device, modules[i], vk->vkCPUAlloc);
        }
    }

    return (VkOptShader){
        .code = code
    };

}

void dbc_vkShaderDeinit(DBCVulkanRenderer* vk, VkShader* shader) {
    if (!shader) { return; }

    __dbc_vkUtilShaderDestroyReflectInfo(shader);

    if (shader->pipeline != VK_NULL_HANDLE) {
        vkDestroyPipeline(vk->device, shader->pipeline, vk->vkCPUAlloc);
    }

    if (shader->layout != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(vk->device, shader->layout, vk->vkCPUAlloc);
    }

    if (shader->descriptorSetLayout != VK_NULL_HANDLE) {
        vkDestroyDescriptorSetLayout(vk->device, shader->descriptorSetLayout, vk->vkCPUAlloc);
    }

    memset(shader, 0, sizeof(*shader));
}

VkOptMaterial dbc_vkMaterialInit(DBCVulkanRenderer* vk, VkWindowScope* scope, ssize_t shaderid, ssize_t* nullable textureids) {
    VkShader* shader = dbc_vkGetShader(vk->assets, shaderid);
    if (!shader){ return (VkOptMaterial){ .code = ERR_NO_SHADER }; }

    size_t texCount = 0;
    VkTexture* textures[DBC_MAX_MATERIAL_TEXTURES] = {0};

    for(; texCount < DBC_MAX_MATERIAL_TEXTURES && textureids; texCount++) {
        if (textureids[texCount] < 1) { break; }
        textures[texCount] = dbc_vkGetTexture(vk->assets, textureids[texCount]);
        if (!textures[texCount]) {
            return (VkOptMaterial){ .code = ERR_NO_TEXTURE };
        }
    }

    VkMaterial mat = {
        .shader = shaderid,
    };

    if (textureids) {
        memcpy(mat.textures, textures, sizeof(ssize_t) * DBC_MAX_MATERIAL_TEXTURES);
    }

    VkResult result;

    if (shader->totalBindingCount > 0) {
        mat.primarySize = shader->totalUBOSize;


        mat.frameUBOs = dbc_alloc(vk->pAlloc, scope->maxFrames * sizeof(*mat.frameUBOs));
        if (!mat.frameUBOs) {
            VK_ERROR("Failed to create frame UBO array");
            dbc_vkMaterialDeinit(vk, scope, &mat);
            return (VkOptMaterial){ .code = ERR_ALLOC_FAIL };
        }

        memset(mat.frameUBOs, 0, scope->maxFrames * sizeof(*mat.frameUBOs));

        for(size_t i = 0; i < scope->maxFrames; i++) {
            VkBufferCreateInfo bufInfo = {
                .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
                .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
                .usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                .size = mat.primarySize
            };

            VkAllocationCreateInfo allocInfo = {
                .usage = VK_MEM_USAGE_DYNAMIC
            };

            if ((result = vk->gpuAllocator->vtable.allocBuffer(vk->gpuAllocator, &bufInfo, &allocInfo, &mat.frameUBOs[i].allocatedBuf)) != VK_SUCCESS) {
                VK_ERROR("Failed to create frame UBO {size_t}", i);
                dbc_vkMaterialDeinit(vk, scope, &mat);
                return (VkOptMaterial){ .code = ERR_ALLOC_FAIL };
            }
        }



        VkDescriptorPoolSize poolSize = {
            .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .descriptorCount = scope->maxFrames
        };

        VkDescriptorPoolCreateInfo poolInfo = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
            .poolSizeCount = 1,
            .pPoolSizes = &poolSize,
            .maxSets = scope->maxFrames
        };

        if (!(mat.descriptorSets = dbc_alloc(vk->pAlloc, scope->maxFrames * sizeof(VkDescriptorSet)))) {
            VK_ERROR("Failed to create descriptor set array");
            dbc_vkMaterialDeinit(vk, scope, &mat);
            return (VkOptMaterial){ .code = ERR_SYSCALL_FAIL };
        }

        memset(mat.descriptorSets, 0, scope->maxFrames * sizeof(VkDescriptorSet));

        if ((result = vkCreateDescriptorPool(vk->device, &poolInfo, vk->vkCPUAlloc, &mat.descriptorPool)) != VK_SUCCESS) {
            VK_ERROR("Failed to create descriptor pool: {vkresult}", result);
            dbc_free(vk->pAlloc, mat.descriptorSets);
            return (VkOptMaterial){ .code = ERR_SYSCALL_FAIL };
        }

        VkDescriptorSetLayout* layouts = dbc_alloc(vk->tAlloc, scope->maxFrames * sizeof(VkDescriptorSetLayout));

        if (!layouts) {
            VK_ERROR("Failed to create descriptor set layout array");
            dbc_vkMaterialDeinit(vk, scope, &mat);
            return (VkOptMaterial){ .code = ERR_SYSCALL_FAIL };
        }

        for(size_t i = 0; i < scope->maxFrames; i++) {
            layouts[i] = shader->descriptorSetLayout;
        }

        VkDescriptorSetAllocateInfo allocInfo = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
            .descriptorPool = mat.descriptorPool,
            .descriptorSetCount = scope->maxFrames,
            .pSetLayouts = layouts
        };

        if ((result = vkAllocateDescriptorSets(vk->device, &allocInfo, mat.descriptorSets)) != VK_SUCCESS) {
            VK_ERROR("Failed to create descriptor sets: {vkresult}", result);
            dbc_vkMaterialDeinit(vk, scope, &mat);
            dbc_allocatorReset(vk->tAlloc);
            return (VkOptMaterial){ .code = ERR_SYSCALL_FAIL };
        }

        for(size_t i = 0; i < scope->maxFrames; i++) {
            VkDescriptorBufferInfo bufferInfo = {
                .buffer = mat.frameUBOs[i].allocatedBuf.buffer,
                .offset = 0,
                .range = VK_WHOLE_SIZE
            };

            VkWriteDescriptorSet descriptorWrite = {
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .dstSet = mat.descriptorSets[i],
                .dstBinding = 0,
                .dstArrayElement = 0,
                .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                .descriptorCount = 1,
                .pBufferInfo = &bufferInfo,
            };

            vkUpdateDescriptorSets(vk->device, 1, &descriptorWrite, 0, NULL);
        }


        mat.primaryUBOData = dbc_alloc(vk->pAlloc, mat.primarySize);
        if (!mat.primaryUBOData) {
            dbc_vkMaterialDeinit(vk, scope, &mat);
        }

        // To ensure all the buffers are zeroed
        memset(mat.primaryUBOData, 0, mat.primarySize);
        mat.primaryGeneration = 1;
        

        
        // Copy over the tracking data we need from the shader

        size_t topLevelVars = 0;

        for(size_t i = 0; i < shader->stageCount; i++) {
            topLevelVars += shader->stages[i].bindingCount;
        }

        mat.bufferMapCount = topLevelVars;
        mat.bufferMaps = dbc_alloc(vk->pAlloc, topLevelVars * sizeof(*mat.bufferMaps));

        if (!mat.bufferMaps) {
            VK_ERROR("Failed to create buffer map array");
            dbc_vkMaterialDeinit(vk, scope, &mat);
            dbc_allocatorReset(vk->tAlloc);
            return (VkOptMaterial){ .code = ERR_ALLOC_FAIL };
        }

        memset(mat.bufferMaps, 0, topLevelVars * sizeof(*mat.bufferMaps));

        size_t varWriteIndex = 0;

        for(size_t i = 0; i < shader->stageCount; i++) {
            for(size_t j = 0; j < shader->stages[i].bindingCount; j++) {
                VkBufferMapping mapping = {0};

                VkShaderBinding* binding = &shader->stages[i].bindings[j];
                
                mapping.name = dbc_strdupStr(vk->pAlloc, binding->name);
                mapping.size = binding->size;
                mapping.offset = binding->offset;
                mapping.childCount = binding->uniformCount;

                if (binding->uniformCount > 0) {
                    mapping.children = dbc_alloc(vk->pAlloc, binding->uniformCount * sizeof(VkBufferMapping));

                    if (!mapping.children) {
                        VK_ERROR("Failed to create buffer mapping child info array");
                        dbc_vkMaterialDeinit(vk, scope, &mat);
                        dbc_allocatorReset(vk->tAlloc);
                        return (VkOptMaterial){ .code = ERR_SYSCALL_FAIL };
                    }

                    for(size_t k = 0; k < binding->uniformCount; k++) {
                        VkShaderUniform* uniform = &binding->uniforms[k];
                        VkBufferMapping childMapping = {0};

                        childMapping.name = dbc_strdupStr(vk->pAlloc, uniform->name);
                        childMapping.offset = uniform->offset;
                        childMapping.size = uniform->size;

                        mapping.children[k] = childMapping; 
                    }
                }


                mat.bufferMaps[varWriteIndex] = mapping;
            }
        }




        
        dbc_allocatorReset(vk->tAlloc);
    }








    return (VkOptMaterial){
        .valid = true,
        .material = mat
    };
}

static void __dbc_vkMaterialMappingDeinit(DBCVulkanRenderer* vk, VkBufferMapping* mapArray, size_t mapCount) {
    for(size_t i = 0; i < mapCount; i++) {
        dbc_free(vk->pAlloc, mapArray[i].name);

        if (mapArray[i].childCount > 0) {
            __dbc_vkMaterialMappingDeinit(vk, mapArray[i].children, mapArray[i].childCount);
        }
    }

    dbc_free(vk->pAlloc, mapArray);
}

void dbc_vkMaterialDeinit(DBCVulkanRenderer* vk, VkWindowScope* scope, VkMaterial* material) {
    __dbc_vkMaterialMappingDeinit(vk, material->bufferMaps, material->bufferMapCount);

    if (material->frameUBOs) {
        for(size_t i = 0; i < scope->maxFrames; i++) {
            if (material->frameUBOs[i].allocatedBuf.buffer != VK_NULL_HANDLE) {
                vk->gpuAllocator->vtable.destroyBuffer(vk->gpuAllocator, &material->frameUBOs[i].allocatedBuf);
            }
        }

        dbc_free(vk->pAlloc, material->frameUBOs);
    }

    if (material->descriptorPool) {
        vkDestroyDescriptorPool(vk->device, material->descriptorPool, vk->vkCPUAlloc);
        dbc_free(vk->pAlloc, material->descriptorSets);

        material->descriptorPool = VK_NULL_HANDLE;
        material->descriptorSets = NULL;
    }

    if (material->primaryUBOData) {
        dbc_free(vk->pAlloc, material->primaryUBOData);
        material->primaryUBOData = NULL;
    }
}