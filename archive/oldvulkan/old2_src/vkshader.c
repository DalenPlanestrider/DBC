#include "dbc/render/vulkan/vkshader.h"

#include <dbc/render/vulkan/vkutilfuncs.h>

#include "dbc/render/vulkan/vkrenderer.h"
#include "dbc/render/vulkan/spirv_reflect.h"

#define VK_VERBOSE(log, ...) dbc_logWrite(log, DBC_LOGLEVEL_VERBOSE, __VA_ARGS__)
#define VK_TRACE(log, ...) dbc_logWrite(log, DBC_LOGLEVEL_TRACE, __VA_ARGS__)
#define VK_INFO(log, ...) dbc_logWrite(log, DBC_LOGLEVEL_INFO, __VA_ARGS__)
#define VK_WARN(log, ...) dbc_logWrite(log, DBC_LOGLEVEL_WARN, __VA_ARGS__)
#define VK_ERROR(log, ...) dbc_logWrite(log, DBC_LOGLEVEL_ERROR, __VA_ARGS__)
#define VK_FATAL(log, ...) dbc_logWrite(log, DBC_LOGLEVEL_FATAL, __VA_ARGS__)

typedef struct {
    VkRenderer* renderer;
    VkShader* shader;
    DBCShaderStage* stage;

    SpvReflectShaderModule module;

    SpvReflectDescriptorSet** descriptorSets;
    size_t descriptorSetCount;

    SpvReflectDescriptorBinding* binding;
    VkShaderLocation* bindingLoc;
    VkShaderLocation* tempBindings;

    SpvReflectBlockVariable* var;
    VkShaderLocation* varLoc;
} IntrospectContext;

ErrorCode __dbc_vkShaderIntrospectMembers(IntrospectContext* ctx) {
    ErrorCode code;

    SpvReflectBlockVariable* var = ctx->var;
    VkShaderLocation* varLoc = ctx->varLoc;

    varLoc->childCount = var->member_count;

    if (!((varLoc->children = dbc_alloc(ctx->shader->alloc, varLoc->childCount * sizeof(VkShaderLocation))))) {
        return ERR_ALLOC_FAIL;
    }

    for(size_t i = 0; i < var->member_count; i++) {
        SpvReflectBlockVariable* childvar = &var->members[i];
        VkShaderLocation* loc = &varLoc->children[i];

        loc->name = dbc_strdupCstr(ctx->shader->alloc, childvar->name);
        loc->size = childvar->size;
        loc->offset = childvar->absolute_offset;
        loc->type = VK_SHADER_LOCATION_MEMBER;

        if (childvar->member_count > 0) {
            var = childvar;
            varLoc = loc;

            if ((code = __dbc_vkShaderIntrospectMembers(ctx))) { return code; }
        }
    }

    return ERR_SUCCESS;
}

ErrorCode __dbc_vkShaderIntrospectBindingMembers(IntrospectContext* ctx) {
    ErrorCode code;

    SpvReflectDescriptorBinding* binding = ctx->binding;
    VkShaderLocation* bindingLoc = ctx->bindingLoc;

    bindingLoc->childCount = binding->block.member_count;

    size_t arrayBytes = bindingLoc->childCount * sizeof(VkShaderLocation);
    if (!((bindingLoc->children = dbc_alloc(ctx->shader->alloc, arrayBytes)))) {
        return ERR_ALLOC_FAIL;
    }

    memset(bindingLoc->children, 0, arrayBytes);

    for(size_t i = 0; i < binding->block.member_count; i++) {
        SpvReflectBlockVariable* var = &binding->block.members[i];
        VkShaderLocation* loc = &bindingLoc->children[i];

        loc->name = dbc_strdupCstr(ctx->shader->alloc, var->name);
        loc->size = var->size;
        loc->offset = var->absolute_offset;
        loc->type = VK_SHADER_LOCATION_MEMBER;

        if (var->member_count > 0) {
            ctx->var = var;
            ctx->varLoc = loc;

            if ((code = __dbc_vkShaderIntrospectMembers(ctx))) { return code; }
        }
    }

    return ERR_SUCCESS;
}

ErrorCode __dbc_vkShaderIntrospectBinding(IntrospectContext* ctx, size_t srcSetIndex, size_t dstSetIndex) {
    ErrorCode code;

    SpvReflectDescriptorSet* set = ctx->descriptorSets[srcSetIndex];
    VkShaderLocation* setLoc = &ctx->shader->descriptorSets[dstSetIndex];

    setLoc->childCount = set->binding_count;

    if (!((setLoc->children = dbc_alloc(ctx->shader->alloc, set->binding_count * sizeof(VkShaderLocation))))) {
        return ERR_ALLOC_FAIL;
    }

    for(size_t i = 0; i < set->binding_count; i++) {
        SpvReflectDescriptorBinding* binding = set->bindings[i];
        VkShaderLocation* loc = &setLoc->children[i];

        memset(loc, 0, sizeof(*loc));

        loc->name = dbc_strdupCstr(ctx->shader->alloc, binding->name);
        loc->size = binding->block.size;
        loc->offset = binding->block.absolute_offset;
        loc->type = VK_SHADER_LOCATION_BINDING;
        loc->as.binding.id = binding->binding;
        loc->as.binding.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; // TODO: actually the binding's type, instead of assuming it's a uniform buffer

        if (binding->block.member_count > 0) {
            ctx->binding = binding;
            ctx->bindingLoc = loc;

            if ((code = __dbc_vkShaderIntrospectBindingMembers(ctx))) { return code; }
        }
    }


    // TODO: more comprehensive validation, move this to a function for that. Will require storing type name
    // Some guideline checks

    if (set->set == VK_SHADER_GLOBAL_SET_INDEX) {
        for(size_t i = 0; i < set->binding_count; i++) {
            SpvReflectDescriptorBinding* binding = set->bindings[i];

            if (!dbc_strequalCToC(binding->type_description->type_name, "Global")) {
                VK_WARN(ctx->renderer->vklog, "Shader has layout(set = {uint32_t}, binding = 0), and its type name is not Global. Ensure you're using the global structure there.", set->set);
            }

            if (binding->binding == 0) { break; }
        }
    }
    else if (set->set == VK_SHADER_PASS_SET_INDEX) {
        for(size_t i = 0; i < set->binding_count; i++) {
            SpvReflectDescriptorBinding* binding = set->bindings[i];

            if (!dbc_strequalCToC(binding->type_description->type_name, "Pass")) {
                VK_WARN(ctx->renderer->vklog, "Shader has layout(set = {uint32_t}, binding = 0), and its type name is not Pass. Ensure you're using the pass structure there.", set->set);
            }

            if (binding->binding == 0) { break; }
        }
    }
    else if (set->set == VK_SHADER_MATERIAL_SET_INDEX) {
        for(size_t i = 0; i < set->binding_count; i++) {
            SpvReflectDescriptorBinding* binding = set->bindings[i];

            if (!dbc_strequalCToC(binding->type_description->type_name, "Material")) {
                VK_WARN(ctx->renderer->vklog, "Shader has layout(set = {uint32_t}, binding = 0), and its type name is not Material. Ensure you're using a material buffer there", set->set);
            }

            if (binding->binding == 0) { break; }
        }
    }
    else if (set->set == VK_SHADER_OBJECT_SET_INDEX) {
        for(size_t i = 0; i < set->binding_count; i++) {
            SpvReflectDescriptorBinding* binding = set->bindings[i];

            if (!dbc_strequalCToC(binding->type_description->type_name, "Object")) {
                VK_WARN(ctx->renderer->vklog, "Shader has layout(set = {uint32_t}, binding = 0), and its type name is not Object. Ensure you're using an object buffer there", set->set);
            }

            if (binding->binding == 0) { break; }
        }

    }

    return ERR_SUCCESS;
}

ErrorCode __dbc_vkShaderIntrospectSets(IntrospectContext* ctx) {
    SpvReflectResult result;
    uint32_t setCount;

    if ((result = spvReflectEnumerateDescriptorSets(&ctx->module, &setCount, NULL) != SPV_REFLECT_RESULT_SUCCESS) != SPV_REFLECT_RESULT_SUCCESS)  {
        return dbc_spvErrToDBCErr(result);
    }

    if (setCount == 0) { return ERR_SUCCESS; }

    ctx->descriptorSets = dbc_alloc(dbc_scratchAllocator(), setCount * sizeof(SpvReflectDescriptorSet));
    if (!ctx->descriptorSets) { return ERR_ALLOC_FAIL; }

    if ((result = spvReflectEnumerateDescriptorSets(&ctx->module, &setCount, ctx->descriptorSets)) != SPV_REFLECT_RESULT_SUCCESS) {
        return dbc_spvErrToDBCErr(result);
    }

    ErrorCode code;
    for(size_t i = 0; i < setCount; i++) {
        SpvReflectDescriptorSet* set = ctx->descriptorSets[i];

        if (set->set >= VK_SHADER_MAX_DESCRIPTORS) {
            VK_ERROR(ctx->renderer->vklog, "Shader uses descriptor set {uint32_}, but the max allowed is {uint32_t}", set->set, (uint32_t)VK_SHADER_MAX_DESCRIPTORS);
            return ERR_PARSE_FAIL;
        }

        VkShaderLocation* loc = &ctx->shader->descriptorSets[set->set];

        // Set already accounted for
        if (loc->type != VK_SHADER_LOCATION_NONE) {
            continue;
        }


        loc->name = NULL;
        loc->offset = 0;
        loc->size = 0;
        loc->type = VK_SHADER_LOCATION_SET;

        if ((code = __dbc_vkShaderIntrospectBinding(ctx, i, set->set))) { return code; }


        for(size_t j = 0; j < loc->childCount; j++) {
            loc->size += loc->children[j].size;
        }

        loc->as.set.id = set->set;

        ctx->shader->descriptorSetCount++;
    }


    return ERR_SUCCESS;
}

ErrorCode __dbc_vkShaderIntrospectInputs(IntrospectContext* ctx) {
    uint32_t inputcount;
    SpvReflectResult result;

    if ((result = spvReflectEnumerateInputVariables(&ctx->module, &inputcount, NULL)) != SPV_REFLECT_RESULT_SUCCESS) {
        return dbc_spvErrToDBCErr(result);
    }

    if (inputcount == 0) { return ERR_SUCCESS; }

    SpvReflectInterfaceVariable** interfaceVariables = dbc_alloc(dbc_scratchAllocator(), inputcount * sizeof(SpvReflectInterfaceVariable*));
    if ((result = spvReflectEnumerateInputVariables(&ctx->module, &inputcount, interfaceVariables)) != SPV_REFLECT_RESULT_SUCCESS) {
        return dbc_spvErrToDBCErr(result);
    }

    if (inputcount == 1) {
        if (dbc_strequalCToC(interfaceVariables[0]->name, "gl_VertexIndex")) {
            return ERR_SUCCESS;
        }
    }

    ctx->shader->inputCount = inputcount;

    if (!((ctx->shader->inputs = dbc_alloc(ctx->shader->alloc, inputcount * sizeof(VkShaderLocation))))) {
        return ERR_ALLOC_FAIL;
    }

    size_t offset = 0;
    for(size_t i = 0; i < inputcount; i++) {
        VkShaderLocation* loc = &ctx->shader->inputs[i];
        const SpvReflectInterfaceVariable* var = interfaceVariables[i];

        memset(loc, 0, sizeof(*loc));

        loc->name = dbc_strdupCstr(ctx->shader->alloc, var->name);

        switch(var->format) {
            case SPV_REFLECT_FORMAT_R32_SFLOAT:
            case SPV_REFLECT_FORMAT_R32_SINT:
                loc->size = 4; break;
            case SPV_REFLECT_FORMAT_R32G32_SFLOAT:
            case SPV_REFLECT_FORMAT_R32G32_SINT:
                loc->size = 8; break;
            case SPV_REFLECT_FORMAT_R32G32B32_SFLOAT:
            case SPV_REFLECT_FORMAT_R32G32B32_SINT:
                loc->size = 12; break;
            case SPV_REFLECT_FORMAT_R32G32B32A32_SFLOAT:
            case SPV_REFLECT_FORMAT_R32G32B32A32_SINT:
                loc->size = 16; break;
            default:
                return ERR_PARSE_FAIL;
        }

        loc->offset = offset;
        loc->type = VK_SHADER_LOCATION_INPUT;

        offset += loc->size;

        loc->as.input.location = var->location;
        loc->as.input.format = (VkFormat)var->format; // compatible enums
    }

    return ERR_SUCCESS;
}

ErrorCode __dbc_vkShaderIntrospectStage(IntrospectContext* ctx) {
    ErrorCode code;
    SpvReflectResult result;

    if ((result = spvReflectCreateShaderModule(ctx->stage->len, ctx->stage->code, &ctx->module)) != SPV_REFLECT_RESULT_SUCCESS) {
        return dbc_spvErrToDBCErr(result);
    }


    if (ctx->stage->type == DBC_SHADER_STAGE_VERTEX) {
        if ((code = __dbc_vkShaderIntrospectInputs(ctx))) { goto fail; }
    }

    if ((code = __dbc_vkShaderIntrospectSets(ctx))) { goto fail; }

fail:
    spvReflectDestroyShaderModule(&ctx->module);
    return code;
}

ErrorCode __dbc_vkShaderIntrospect(VkRenderer* renderer, VkShader* shader, DBCShaderStage* stages, size_t stageCount) {

    ErrorCode code;
    for(size_t i = 0; i < stageCount; i++) {
        IntrospectContext ctx = {
            .renderer = renderer,
            .shader = shader,
            .stage = &stages[i]
        };

        if ((code = __dbc_vkShaderIntrospectStage(&ctx))) { return code; }
    }

    for(size_t i = 0; i < shader->inputCount; i++) {
        shader->vertexStride += shader->inputs[i].size;
    }

    return ERR_SUCCESS;
}

void __dbc_vkRecurseFreeLoc(DBCAllocator* a, VkShaderLocation* loc) {
    dbc_free(a, loc->name);

    for(size_t i = 0; i < loc->childCount; i++) {
        __dbc_vkRecurseFreeLoc(a, &loc->children[i]);
    }

    dbc_free(a, loc->children);
}

void __dbc_vkShaderDeinit(VkShader* self, VkRenderer* renderer) {
    for(size_t i = 0; i < self->inputCount; i++) {
        __dbc_vkRecurseFreeLoc(self->alloc, &self->inputs[i]);
    }

    for(size_t i = 0; i < VK_FRAMEBUFFER_ATTACHMENTS; i++) {
        if (self->descriptorSets[i].type != VK_SHADER_LOCATION_NONE) {
            __dbc_vkRecurseFreeLoc(self->alloc, &self->descriptorSets[i]);
        }
    }

    for(size_t i = 0; i < self->pushConstantCount; i++) {
        __dbc_vkRecurseFreeLoc(self->alloc, &self->pushConstants[i]);
    }

    dbc_free(self->alloc, self->inputs);
    //dbc_free(self->alloc, self->descriptorSets);
    dbc_free(self->alloc, self->pushConstants);

    if (self->pipeline != VK_NULL_HANDLE) {
        vkDestroyPipeline(renderer->global.device, self->pipeline, renderer->global.cpualloc);
    }

    if (self->layout != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(renderer->global.device, self->layout, renderer->global.cpualloc);
    }

    //if (self->descriptorLayouts) {
        for(size_t i = 0; i < VK_FRAMEBUFFER_ATTACHMENTS; i++) {
            if (self->descriptorLayouts[i] != VK_NULL_HANDLE) {
                vkDestroyDescriptorSetLayout(renderer->global.device, self->descriptorLayouts[i], renderer->global.cpualloc);
            }
        }

        //dbc_free(self->alloc, self->descriptorLayouts);
    //}

    DBCAllocator* a = self->alloc;
    memset(self, 0, sizeof(*self));
    dbc_free(a, self);
}

ErrorCode dbc_vkShaderInit(VkRenderer* renderer, DBCShaderStage* stages, size_t stageCount, VkShader** shaderOut) {
    ErrorCode code;
    VkResult result;

    VkShader* shader = dbc_alloc(renderer->alloc, sizeof(VkShader));
    if (!shader) { return ERR_ALLOC_FAIL; }

    memset(shader, 0, sizeof(*shader));

    shader->alloc = renderer->alloc;

    DBC_SCRATCH_PUSH();

    size_t moduleCount = 0;
    if ((code = __dbc_vkShaderIntrospect(renderer, shader, stages, stageCount))) {
        goto fail;
    }

    VkShaderModule* modules = dbc_alloc(dbc_scratchAllocator(), stageCount * sizeof(VkShaderModule));
    if (!modules) { code = ERR_ALLOC_FAIL; goto fail; }

    for(size_t i = 0; i < stageCount; i++) {
        VkShaderModuleCreateInfo createInfo = {
            .sType =  VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
            .codeSize = stages[i].len,
            .pCode = stages[i].code
        };

        if ((result = vkCreateShaderModule(renderer->global.device, &createInfo, renderer->global.cpualloc, &modules[i])) != VK_SUCCESS) {
            code = dbc_vkErrToDBCErr(result);
            goto fail;
        }

        moduleCount++;
    }

    VkPipelineShaderStageCreateInfo* pipelineStages = dbc_alloc(dbc_scratchAllocator(), stageCount * sizeof(VkPipelineShaderStageCreateInfo));
    if (!pipelineStages) { code = ERR_ALLOC_FAIL; goto fail; }

    for(size_t i = 0; i < stageCount; i++) {
        pipelineStages[i] = (VkPipelineShaderStageCreateInfo){
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .module = modules[i],
            .pName = "main"
        };

        switch(stages[i].type) {
            case DBC_SHADER_STAGE_VERTEX: pipelineStages[i].stage = VK_SHADER_STAGE_VERTEX_BIT; break;
            case DBC_SHADER_STAGE_FRAGMENT: pipelineStages[i].stage = VK_SHADER_STAGE_FRAGMENT_BIT; break;
            case DBC_SHADER_STAGE_COMPUTE: pipelineStages[i].stage = VK_SHADER_STAGE_COMPUTE_BIT; break;
            case DBC_SHADER_STAGE_GEOMETRY: pipelineStages[i].stage = VK_SHADER_STAGE_GEOMETRY_BIT; break;
            case DBC_SHADER_STAGE_TESSELLATION_EVAL: pipelineStages[i].stage = VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT; break;
            case DBC_SHADER_STAGE_TESSELLATION_CONTROL: pipelineStages[i].stage = VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT; break;
            default:
                code = ERR_ILLEGAL_PARAMS;
                goto fail;
        }
    }

    VkDynamicState dynamicStates[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };

    VkPipelineDynamicStateCreateInfo dynamicState = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
        .dynamicStateCount = sizeof(dynamicStates) / sizeof(dynamicStates[0]),
        .pDynamicStates = dynamicStates
    };

    VkPipelineVertexInputStateCreateInfo vertexInputInfo = {
        .sType =  VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,

    };

    VkVertexInputBindingDescription vertexBinding = {
        .binding = 0,
        .stride = shader->vertexStride,
        .inputRate = VK_VERTEX_INPUT_RATE_VERTEX
    };

    if (shader->inputCount > 0) {

        VkVertexInputAttributeDescription* attributes = dbc_alloc(dbc_scratchAllocator(), shader->inputCount * sizeof(VkVertexInputAttributeDescription));

        for(size_t i = 0; i < shader->inputCount; i++) {
            attributes[i] = (VkVertexInputAttributeDescription){
                .binding = 0,
                .location = shader->inputs[i].as.input.location,
                .format = shader->inputs[i].as.input.format,
                .offset = shader->inputs[i].offset
            };
        }

        vertexInputInfo.vertexBindingDescriptionCount = 1;
        vertexInputInfo.pVertexBindingDescriptions = &vertexBinding;
        vertexInputInfo.vertexAttributeDescriptionCount = shader->inputCount;
        vertexInputInfo.pVertexAttributeDescriptions = attributes;
    }

    VkPipelineInputAssemblyStateCreateInfo inputAssembly = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,.
        primitiveRestartEnable = VK_FALSE
    };

    VkPipelineViewportStateCreateInfo viewportState = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1,
        .scissorCount = 1
    };

    VkPipelineRasterizationStateCreateInfo rasterizer = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .depthClampEnable = VK_FALSE,
        .polygonMode = VK_POLYGON_MODE_FILL,
#if VK_FLIP_VIEWPORT
        .cullMode = VK_CULL_MODE_FRONT_BIT,
#else
        .cullMode = VK_CULL_MODE_BACK_BIT,
#endif
        .lineWidth = 1.0f,
        .frontFace = VK_FRONT_FACE_CLOCKWISE
    };

    VkPipelineMultisampleStateCreateInfo multisampling = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .sampleShadingEnable = VK_FALSE,
        .rasterizationSamples = 1
    };

    VkPipelineColorBlendAttachmentState colorBlendAttachment = {
        .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
        .blendEnable = VK_FALSE
    };

    VkPipelineColorBlendStateCreateInfo colorBlending = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .logicOpEnable = VK_FALSE,
        .attachmentCount = 1,
        .pAttachments = &colorBlendAttachment
    };

    VkPipelineLayoutCreateInfo layoutInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
    };

    if (shader->descriptorSetCount > 0) {
        uint32_t found = 0;

        for(size_t i = 0; i < VK_SHADER_MAX_DESCRIPTORS; i++) {
            VkShaderLocation* set = &shader->descriptorSets[i];

            if (found == shader->descriptorSetCount) { break; }

            shader->descriptorLayoutCount++;

            VkDescriptorSetLayoutCreateInfo descLayoutInfo = {
                .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
            };

            if (set->type != VK_SHADER_LOCATION_NONE) {
                found++;
                VkDescriptorSetLayoutBinding* bindings = dbc_alloc(dbc_scratchAllocator(), set->childCount * sizeof(VkDescriptorSetLayoutBinding));

                for(size_t j = 0; j < set->childCount; j++) {
                    VkShaderLocation* bind = &set->children[j];

                    bindings[j].binding = bind->as.binding.id;
                    bindings[j].descriptorType = bind->as.binding.type;
                    bindings[j].descriptorCount = 1; // TODO: introspect this
                    bindings[j].stageFlags = VK_SHADER_STAGE_VERTEX_BIT; // TODO: introspect this
                }

                descLayoutInfo.bindingCount = set->childCount;
                descLayoutInfo.pBindings = bindings;
            }

            if ((result = vkCreateDescriptorSetLayout(renderer->global.device, &descLayoutInfo, renderer->global.cpualloc, &shader->descriptorLayouts[i])) != VK_SUCCESS) {
                code = dbc_vkErrToDBCErr(result);
                goto fail;
            }
        }

        layoutInfo.pSetLayouts = shader->descriptorLayouts;
        layoutInfo.setLayoutCount = shader->descriptorLayoutCount;
    }

    if (vkCreatePipelineLayout(renderer->global.device, &layoutInfo, renderer->global.cpualloc, &shader->layout) != VK_SUCCESS) {
        code = ERR_LIBRARY_CALL_FAIL;
        goto fail;
    }

    VkPipelineRenderingCreateInfoKHR renderingInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
        .colorAttachmentCount = 1,
        .pColorAttachmentFormats = &renderer->global.physicalDeviceInfo.bestSurfaceFormat.format
    };

    VkGraphicsPipelineCreateInfo pipelineInfo = {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .stageCount = stageCount,
        .pStages = pipelineStages,
        .pVertexInputState = &vertexInputInfo,
        .pInputAssemblyState = &inputAssembly,
        .pViewportState = &viewportState,
        .pRasterizationState = &rasterizer,
        .pMultisampleState = &multisampling,
        .pColorBlendState = &colorBlending,
        .pDynamicState = &dynamicState,
        .layout = shader->layout,
        .renderPass = VK_OPT_EXT_DYNAMIC_RENDER_SUPPORTED ? VK_NULL_HANDLE : VK_NULL_HANDLE, // TODO: put this in once render passes are implemented
        .pNext = VK_OPT_EXT_DYNAMIC_RENDER_SUPPORTED ? &renderingInfo : NULL
    };

    if (vkCreateGraphicsPipelines(renderer->global.device, VK_NULL_HANDLE, 1, &pipelineInfo, renderer->global.cpualloc, &shader->pipeline) != VK_SUCCESS) {
        code = ERR_LIBRARY_CALL_FAIL;
        goto fail;
    }


    shader->deinit = __dbc_vkShaderDeinit;
    *shaderOut = shader;

fail:
    if (code) {
        __dbc_vkShaderDeinit(shader, renderer);
    }

    for(size_t i = 0; i < moduleCount; i++) {
        vkDestroyShaderModule(renderer->global.device, modules[i], renderer->global.cpualloc);
    }

    DBC_SCRATCH_POP();
    return code;
}
