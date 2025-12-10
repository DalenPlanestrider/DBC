#include "dbc/render/vulkan/vkshader.h"
#include "dbc/core/core.h"
#include "dbc/format/glsl.h"
#include "dbc/render/vulkan/vkextension.h"
#include "dbc/render/vulkan/vklog.h"
#include "dbc/render/vulkan/vksystem.h"
#include "dbc/render/vulkan/vkrendersource.h"

#if DBC_LIBRARY_SPIRV_REFLECT_PRESENT
#include <spirv_reflect.h>

static ErrorCode dbc_vkShaderTypeInfoFromSpvBlock(const SpvReflectBlockVariable* block, DBCVkShaderVarInfo* info) {
    ErrorCode code = ERR_SUCCESS;

    DBCVkShaderVarInfo varInfo = {};

    for (size_t i = 0; i < sizeof(SpvReflectTypeFlags); i++) {
        SpvReflectTypeFlags flag = (SpvReflectTypeFlags)(1 << i);

        if (flag & block->type_description->type_flags) {
            switch (flag) {
                case SPV_REFLECT_TYPE_FLAG_UNDEFINED:
                case SPV_REFLECT_TYPE_FLAG_VOID:
                case SPV_REFLECT_TYPE_FLAG_EXTERNAL_BLOCK:
                case SPV_REFLECT_TYPE_FLAG_EXTERNAL_ACCELERATION_STRUCTURE:
                case SPV_REFLECT_TYPE_FLAG_EXTERNAL_MASK:
                case SPV_REFLECT_TYPE_FLAG_REF:
                    continue;
                case SPV_REFLECT_TYPE_FLAG_EXTERNAL_IMAGE:
                    if (varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_FLOAT) {
                        varInfo.typeFlags &= ~DBCVK_SHADER_VAR_FLAG_FLOAT;
                        varInfo.numeric.signedness = false;
                        varInfo.numeric.width = 0;
                    }
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_IMAGE;
                    break;
                case SPV_REFLECT_TYPE_FLAG_EXTERNAL_SAMPLER:
                    if (varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_FLOAT) {
                        varInfo.typeFlags &= ~DBCVK_SHADER_VAR_FLAG_FLOAT;
                        varInfo.numeric.signedness = false;
                        varInfo.numeric.width = 0;
                    }
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_SAMPLER;
                    break;
                case SPV_REFLECT_TYPE_FLAG_EXTERNAL_SAMPLED_IMAGE:
                    if (varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_FLOAT) {
                        varInfo.typeFlags &= ~DBCVK_SHADER_VAR_FLAG_FLOAT;
                        varInfo.numeric.signedness = false;
                        varInfo.numeric.width = 0;
                    }
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_SAMPLER | DBCVK_SHADER_VAR_FLAG_IMAGE;
                    break;
                case SPV_REFLECT_TYPE_FLAG_BOOL:
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_BOOL;
                    break;
                case SPV_REFLECT_TYPE_FLAG_INT:
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_INT;
                    varInfo.numeric.signedness = block->numeric.scalar.signedness;
                    break;
                case SPV_REFLECT_TYPE_FLAG_FLOAT:
                    varInfo.numeric.signedness = true;
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_FLOAT;
                    break;
                case SPV_REFLECT_TYPE_FLAG_VECTOR:
                    if (varInfo.typeFlags ^ DBCVK_SHADER_VAR_FLAG_MATRIX) { // Don't set vector for matrices
                        varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_VECTOR;
                        varInfo.vector.components = block->numeric.vector.component_count;
                    }
                    break;
                case SPV_REFLECT_TYPE_FLAG_MATRIX:
                    if (varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_VECTOR) { // Unset vector for matrices
                        varInfo.typeFlags &= ~DBCVK_SHADER_VAR_FLAG_VECTOR;
                    }

                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_MATRIX;
                    varInfo.matrix.columns = block->numeric.matrix.column_count;
                    varInfo.matrix.rows = block->numeric.matrix.row_count;
                    break;
                case SPV_REFLECT_TYPE_FLAG_STRUCT:
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_STRUCT;
                    break;
                case SPV_REFLECT_TYPE_FLAG_ARRAY:
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_ARRAY;

                    if (block->array.dims_count > 1) {
                        code = ERR_PARSE_FAIL;
                        goto end;
                    }

                    varInfo.arrayLength = block->array.dims[0];
                    break;
            }
        }
    }

    varInfo.numeric.width = block->numeric.scalar.width;
    dbc_strncpyC(varInfo.typeName, block->type_description->type_name, DBCVK_SHADER_MAX_STRING);

end:
    if (!code) { *info = varInfo; }
    return code;
}

static ErrorCode dbc_shaderTypeInfoFromSpvBinding(const SpvReflectDescriptorBinding* binding, DBCVkShaderVarInfo* infoOut) {
    ErrorCode code = ERR_SUCCESS;

    DBCVkShaderVarInfo varInfo = {};

    const SpvReflectBlockVariable* block = &binding->block;

    for(size_t i = 0; i < sizeof(SpvReflectTypeFlags) * 8; i++) {
        SpvReflectTypeFlags flag = (1 << i);

        if (flag & binding->type_description->type_flags) {
            switch(flag) {
                case SPV_REFLECT_TYPE_FLAG_UNDEFINED:
                case SPV_REFLECT_TYPE_FLAG_VOID:
                case SPV_REFLECT_TYPE_FLAG_EXTERNAL_BLOCK:
                case SPV_REFLECT_TYPE_FLAG_EXTERNAL_ACCELERATION_STRUCTURE:
                case SPV_REFLECT_TYPE_FLAG_EXTERNAL_MASK:
                case SPV_REFLECT_TYPE_FLAG_REF:
                    continue;
                case SPV_REFLECT_TYPE_FLAG_EXTERNAL_IMAGE:
                    if (varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_FLOAT) {
                        varInfo.typeFlags &= ~DBCVK_SHADER_VAR_FLAG_FLOAT;
                        varInfo.numeric.signedness = false;
                        varInfo.numeric.width = 0;
                    }
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_IMAGE;
                    break;
                case SPV_REFLECT_TYPE_FLAG_EXTERNAL_SAMPLER:
                    if (varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_FLOAT) {
                        varInfo.typeFlags &= ~DBCVK_SHADER_VAR_FLAG_FLOAT;
                        varInfo.numeric.signedness = false;
                        varInfo.numeric.width = 0;
                    }
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_SAMPLER;
                    break;
                case SPV_REFLECT_TYPE_FLAG_EXTERNAL_SAMPLED_IMAGE:
                    if (varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_FLOAT) {
                        varInfo.typeFlags &= ~DBCVK_SHADER_VAR_FLAG_FLOAT;
                        varInfo.numeric.signedness = false;
                        varInfo.numeric.width = 0;
                    }
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_SAMPLER | DBCVK_SHADER_VAR_FLAG_IMAGE;
                    break;
                case SPV_REFLECT_TYPE_FLAG_BOOL:
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_BOOL;
                    break;
                case SPV_REFLECT_TYPE_FLAG_INT:
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_INT;
                    varInfo.numeric.signedness = block->numeric.scalar.signedness;
                    break;
                case SPV_REFLECT_TYPE_FLAG_FLOAT:
                    if (((varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_IMAGE) == 0) && ((varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_SAMPLER) == 0)) {
                        varInfo.numeric.signedness = true;
                        varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_FLOAT;
                    }
                    break;
                case SPV_REFLECT_TYPE_FLAG_VECTOR:
                    if (varInfo.typeFlags ^ DBCVK_SHADER_VAR_FLAG_MATRIX) { // Don't set vector for matrices
                        varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_VECTOR;
                        varInfo.vector.components = block->numeric.vector.component_count;
                    }
                    break;
                case SPV_REFLECT_TYPE_FLAG_MATRIX:
                    if (varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_VECTOR) {
                        varInfo.typeFlags &= ~DBCVK_SHADER_VAR_FLAG_VECTOR;
                    }

                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_MATRIX;
                    varInfo.matrix.columns = block->numeric.matrix.column_count;
                    varInfo.matrix.rows = block->numeric.matrix.row_count;
                    break;
                case SPV_REFLECT_TYPE_FLAG_STRUCT:
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_STRUCT;
                    break;
                case SPV_REFLECT_TYPE_FLAG_ARRAY:
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_ARRAY;


                    if (binding->array.dims_count > 1) {
                        code = ERR_PARSE_FAIL;
                        goto end;
                    }

                    varInfo.arrayLength = binding->array.dims[0];
                    break;
            }
        }
    }

    varInfo.numeric.width = block->numeric.scalar.width;

    if (binding->type_description->type_name && binding->type_description->type_name[0] != '\0') {
        dbc_strncpyC(varInfo.typeName, binding->type_description->type_name, DBCVK_SHADER_MAX_STRING);
    }

end:
    if (!code) { *infoOut = varInfo; }
    return code;
}

static ErrorCode dbc_shaderTypeInfoFromSpvInterface(const SpvReflectInterfaceVariable* var, DBCVkShaderVarInfo* infoOut) {
    ErrorCode code = ERR_SUCCESS;
    DBCVkShaderVarInfo varInfo = { 0 };

    for (size_t i = 0; i < sizeof(SpvReflectTypeFlags) * 8; i++) {
        SpvReflectTypeFlags flag = (SpvReflectTypeFlags)(1 << i);

        if (flag & var->type_description->type_flags) {
            switch(flag) {
                case SPV_REFLECT_TYPE_FLAG_UNDEFINED:
                case SPV_REFLECT_TYPE_FLAG_VOID:
                case SPV_REFLECT_TYPE_FLAG_EXTERNAL_BLOCK:
                case SPV_REFLECT_TYPE_FLAG_EXTERNAL_ACCELERATION_STRUCTURE:
                case SPV_REFLECT_TYPE_FLAG_EXTERNAL_MASK:
                case SPV_REFLECT_TYPE_FLAG_REF:
                    continue;
                case SPV_REFLECT_TYPE_FLAG_EXTERNAL_IMAGE:
                    if (varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_FLOAT) {
                        varInfo.typeFlags &= ~DBCVK_SHADER_VAR_FLAG_FLOAT;
                        varInfo.numeric.signedness = false;
                        varInfo.numeric.width = 0;
                    }
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_IMAGE;
                    break;
                case SPV_REFLECT_TYPE_FLAG_EXTERNAL_SAMPLER:
                    if (varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_FLOAT) {
                        varInfo.typeFlags &= ~DBCVK_SHADER_VAR_FLAG_FLOAT;
                        varInfo.numeric.signedness = false;
                        varInfo.numeric.width = 0;
                    }
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_SAMPLER;
                    break;
                case SPV_REFLECT_TYPE_FLAG_EXTERNAL_SAMPLED_IMAGE:
                    if (varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_FLOAT) {
                        varInfo.typeFlags &= ~DBCVK_SHADER_VAR_FLAG_FLOAT;
                        varInfo.numeric.signedness = false;
                        varInfo.numeric.width = 0;
                    }
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_SAMPLER | DBCVK_SHADER_VAR_FLAG_IMAGE;
                    break;
                case SPV_REFLECT_TYPE_FLAG_BOOL:
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_BOOL;
                    break;
                case SPV_REFLECT_TYPE_FLAG_INT:
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_INT;
                    varInfo.numeric.signedness = var->numeric.scalar.signedness;
                    break;
                case SPV_REFLECT_TYPE_FLAG_FLOAT:
                    if (((varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_IMAGE) == 0) && ((varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_SAMPLER) == 0)) {
                        varInfo.numeric.signedness = true;
                        varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_FLOAT;
                    }
                    break;
                case SPV_REFLECT_TYPE_FLAG_VECTOR:
                    if (varInfo.typeFlags ^ DBCVK_SHADER_VAR_FLAG_MATRIX) { // Don't set vector for matrices
                        varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_VECTOR;
                        varInfo.vector.components = var->numeric.vector.component_count;
                    }
                    break;
                case SPV_REFLECT_TYPE_FLAG_MATRIX:
                    if (varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_VECTOR) {
                        varInfo.typeFlags &= ~DBCVK_SHADER_VAR_FLAG_VECTOR;
                    }

                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_MATRIX;
                    varInfo.matrix.columns = var->numeric.matrix.column_count;
                    varInfo.matrix.rows = var->numeric.matrix.row_count;
                    break;
                case SPV_REFLECT_TYPE_FLAG_STRUCT:
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_STRUCT;
                    break;
                case SPV_REFLECT_TYPE_FLAG_ARRAY:
                    varInfo.typeFlags |= DBCVK_SHADER_VAR_FLAG_ARRAY;


                    if (var->array.dims_count > 1) {
                        code = ERR_PARSE_FAIL;
                        goto end;
                    }

                    varInfo.arrayLength = var->array.dims[0];
                    break;
            }
        }
    }

    varInfo.numeric.width = var->numeric.scalar.width;

    if (var->type_description->type_name && var->type_description->type_name[0] != '\0') {
        dbc_strncpyC(varInfo.typeName, var->type_description->type_name, DBCVK_SHADER_MAX_STRING);
    }
end:
    if (!code) { *infoOut = varInfo; }
    return code;
}

static ErrorCode dbc_vkShaderIntrospectRecursiveMembers(
    DBCVkSystem* system,
    const DBCCmdShaderCreate* data,
    const DBCShaderStage* stage,
    DBCVkShaderLocation* setLoc,
    DBCVkShaderLocation* bindLoc,
    DBCVkShaderLocation* parentMemberLoc,
    SpvReflectShaderModule* module,
    SpvReflectDescriptorSet* set,
    SpvReflectDescriptorBinding* binding,
    SpvReflectBlockVariable* parentBlock,
    DBCVkShader* shader
) {
    ErrorCode code = ERR_SUCCESS;

    parentMemberLoc->childCount = parentBlock->member_count;
    parentMemberLoc->children = dbc_alloc(system->base.allocator, sizeof(*parentMemberLoc->children) * parentBlock->member_count);
    if (!parentMemberLoc->children) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(system, "Failed to allocate member array: {code}", code);
        goto end;
    }

    for (size_t i = 0; i < parentBlock->member_count; i++) {
        SpvReflectBlockVariable* blockVar = &parentBlock->members[i];
        DBCVkShaderLocation* loc = &parentMemberLoc->children[i];

        dbc_strncpy(loc->name, blockVar->name, arraylen(loc->name));
        loc->size = blockVar->size;
        loc->offset = blockVar->absolute_offset;
        loc->type = DBCVK_SHADER_LOCATION_MEMBER;

        try(dbc_vkShaderTypeInfoFromSpvBlock(blockVar, &loc->varInfo)) {
            goto end;
        }

        if (blockVar->member_count > 0) {
            try(dbc_vkShaderIntrospectRecursiveMembers(system, data, stage, setLoc, bindLoc, loc, module, set, binding, blockVar, shader)) {
                goto end;
            }
        }
    }

end:
    return code;
}

static ErrorCode dbc_vkShaderIntrospectBindingMembers(
    DBCVkSystem* system,
    const DBCCmdShaderCreate* data,
    const DBCShaderStage* stage,
    DBCVkShaderLocation* setLoc,
    DBCVkShaderLocation* bindLoc,
    SpvReflectShaderModule* module,
    SpvReflectDescriptorSet* set,
    SpvReflectDescriptorBinding* binding,
    DBCVkShader* shader
) {
    ErrorCode code = ERR_SUCCESS;
    SpvReflectResult result = SPV_REFLECT_RESULT_SUCCESS;

    bindLoc->childCount = binding->block.member_count;
    bindLoc->children = dbc_alloc(system->base.allocator, sizeof(*bindLoc->children) * binding->block.member_count);
    if (!bindLoc->children) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(system, "Failed to allocate binding member array: {code}", code);
        goto end;
    }

    memset(bindLoc->children, 0, sizeof(*bindLoc->children) * binding->block.member_count);

    for (size_t i = 0; i < binding->block.member_count; i++) {
        SpvReflectBlockVariable* blockVar = &binding->block.members[i];
        DBCVkShaderLocation* loc = &bindLoc->children[i];

        dbc_strncpy(loc->name, blockVar->name, arraylen(loc->name));
        loc->size = blockVar->size;
        loc->offset = blockVar->absolute_offset;
        loc->type = DBCVK_SHADER_LOCATION_MEMBER;

        try(dbc_vkShaderTypeInfoFromSpvBlock(blockVar, &loc->varInfo)) {
            goto end;
        }

        if (blockVar->member_count > 0) {
            try(dbc_vkShaderIntrospectRecursiveMembers(system, data, stage, setLoc, bindLoc, loc, module, set, binding, blockVar, shader)) {
                goto end;
            }
        }
    }

end:
    return code;
}

static ErrorCode dbc_vkShaderIntrospectBindings(
    DBCVkSystem* system,
    const DBCCmdShaderCreate* data,
    const DBCShaderStage* stage,
    DBCVkShaderLocation* setLoc,
    SpvReflectShaderModule* module,
    SpvReflectDescriptorSet* set,
    DBCVkShader* shader
) {
    DBC_SCRATCH_PUSH();

    ErrorCode code = ERR_SUCCESS;
    SpvReflectResult result = SPV_REFLECT_RESULT_SUCCESS;

    uint32_t bindingCount;
    SpvReflectDescriptorBinding** bindings;

    result = spvReflectEnumerateDescriptorBindings(module, &bindingCount, NULL);
    if (result != SPV_REFLECT_RESULT_SUCCESS) {
        code = dbc_spvErrToDBCErr(result);
        VK_ERROR(system, "Failed to get binding count: {code}", code);
        goto end;
    }

    bindings = dbc_alloc(dbc_scratchAllocator(), sizeof(*bindings) * bindingCount);
    if (!bindings) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(system, "Failed to allocate binding array: {code}", code);
        goto end;
    }

    result = spvReflectEnumerateDescriptorBindings(module, &bindingCount, bindings);
    if (result != SPV_REFLECT_RESULT_SUCCESS) {
        code = dbc_spvErrToDBCErr(result);
        VK_ERROR(system, "Failed to enumerate bindings: {code}", code);
        goto end;
    }

    uint32_t countForThisSet = 0;
    for (size_t i = 0; i < bindingCount; i++) {
        if (bindings[i]->set == set->set) {
            countForThisSet++;
        }
    }

    setLoc->childCount = countForThisSet;
    setLoc->children = dbc_alloc(system->base.allocator, sizeof(*setLoc->children) * countForThisSet);

    if (!setLoc->children) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(system, "Failed to allocate set children array: {code}", code);
        goto end;
    }

    memset(setLoc->children, 0, sizeof(*setLoc->children) * countForThisSet);

    size_t writeIndex = 0;
    for (size_t i = 0; i < bindingCount; i++) {
        if (bindings[i]->set != set->set) { continue; }

        DBCVkShaderLocation* loc = &setLoc->children[writeIndex++];
        SpvReflectDescriptorBinding* binding = bindings[i];

        try(dbc_shaderTypeInfoFromSpvBinding(binding, &loc->varInfo)) {
            goto end;
        }

        dbc_strncpy(loc->name, binding->name, arraylen(loc->name));
        loc->size = binding->block.size;
        loc->offset = binding->block.absolute_offset;
        loc->type = DBCVK_SHADER_LOCATION_BINDING;
        loc->as.binding.id = binding->binding;

        if ((loc->varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_SAMPLER) && (loc->varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_IMAGE)) {
            loc->as.binding.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        }
        else if (loc->varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_SAMPLER) {
            loc->as.binding.type = VK_DESCRIPTOR_TYPE_SAMPLER;
        }
        else if (loc->varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_IMAGE) {
            loc->as.binding.type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
        }
        else {
            loc->as.binding.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        }

        if (binding->block.array.dims_count > 0) {
            if (binding->block.array.dims_count > 1) {
                VK_ERROR(system, "Multi-dimensional arrays in shaders not supported");
                return ERR_PARSE_FAIL;
            }

            loc->as.binding.descriptorCount = binding->block.array.dims[0];
        }
        else {
            loc->as.binding.descriptorCount = 1;
        }

        switch (stage->type) {
            case DBC_SHADER_STAGE_NONE:
                return ERR_INVALID_STATE;
            case DBC_SHADER_STAGE_VERTEX:
                loc->stages |= VK_SHADER_STAGE_VERTEX_BIT; break;
            case DBC_SHADER_STAGE_FRAGMENT:
                loc->stages |= VK_SHADER_STAGE_FRAGMENT_BIT; break;
            case DBC_SHADER_STAGE_GEOMETRY:
                loc->stages |= VK_SHADER_STAGE_GEOMETRY_BIT; break;
            case DBC_SHADER_STAGE_TESSELLATION_CONTROL:
                loc->stages |= VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT; break;
            case DBC_SHADER_STAGE_TESSELLATION_EVAL:
                loc->stages |= VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT; break;
            case DBC_SHADER_STAGE_COMPUTE:
                loc->stages |= VK_SHADER_STAGE_COMPUTE_BIT; break;
            default:
                return ERR_UNHANDLED_CASE;
        }

        if (binding->block.member_count > 0) {
            try(dbc_vkShaderIntrospectBindingMembers(system, data, stage, setLoc, loc, module, set, binding, shader)) {
                goto end;
            }
        }
    }




    DBC_SCRATCH_POP();
end:
    return code;
}

static ErrorCode dbc_vkShaderIntrospectSets(
    DBCVkSystem* system,
    const DBCCmdShaderCreate* data,
    const DBCShaderStage* stage,
    SpvReflectShaderModule* module,
    DBCVkShader* shader
) {
    DBC_SCRATCH_PUSH();

    ErrorCode code = ERR_SUCCESS;
    SpvReflectResult result = SPV_REFLECT_RESULT_SUCCESS;

    uint32_t setCount;
    SpvReflectDescriptorSet** sets;

    result = spvReflectEnumerateDescriptorSets(module, &setCount, NULL);
    if (result != SPV_REFLECT_RESULT_SUCCESS) {
        code = dbc_spvErrToDBCErr(result);
        VK_ERROR(system, "Failed to get set count: {code}", code);
        goto end;
    }

    sets = dbc_alloc(dbc_scratchAllocator(), sizeof(*sets) * setCount);
    if (!sets) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(system, "Failed to allocate set array: {code}", code);
        goto end;
    }

    result = spvReflectEnumerateDescriptorSets(module, &setCount, sets);
    if (result != SPV_REFLECT_RESULT_SUCCESS) {
        code = dbc_spvErrToDBCErr(result);
        VK_ERROR(system, "Failed to enumerate sets: {code}", code);
        goto end;
    }

    for (size_t i = 0; i < setCount; i++) {
        if (sets[i]->set >= DBCVK_SHADER_MAX_DESCRIPTOR_SETS) {
            code = ERR_PARSE_FAIL;
            VK_ERROR(system, "Set {i} is out of bounds: {code}", i, code);
            goto end;
        }

        DBCVkShaderLocation* loc = &shader->sets[sets[i]->set];
        SpvReflectDescriptorSet* set = sets[i];

        switch (stage->type) {
            case DBC_SHADER_STAGE_NONE:
                code = ERR_INVALID_STATE;
                goto end;
            case DBC_SHADER_STAGE_VERTEX:
                loc->stages |= VK_SHADER_STAGE_VERTEX_BIT; break;
            case DBC_SHADER_STAGE_FRAGMENT:
                loc->stages |= VK_SHADER_STAGE_FRAGMENT_BIT; break;
            case DBC_SHADER_STAGE_GEOMETRY:
                loc->stages |= VK_SHADER_STAGE_GEOMETRY_BIT; break;
            case DBC_SHADER_STAGE_TESSELLATION_CONTROL:
                loc->stages |= VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT; break;
            case DBC_SHADER_STAGE_TESSELLATION_EVAL:
                loc->stages |= VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT; break;
            case DBC_SHADER_STAGE_COMPUTE:
                loc->stages |= VK_SHADER_STAGE_COMPUTE_BIT; break;
            default:
                code = ERR_UNHANDLED_CASE;
                goto end;
        }

        if (loc->type != DBCVK_SHADER_LOCATION_NONE) {
            // Set already accounted for, just need to update stage flags
            // Note! This assumes no conflicting definitions!
            continue;
        }

        loc->offset = 0;
        loc->size = 0;
        loc->type = DBCVK_SHADER_LOCATION_SET;
        loc->as.set.id = set->set;

        try(dbc_vkShaderIntrospectBindings(system, data, stage, loc, module, set, shader)) {
            goto end;
        }

        for (size_t j = 0; j < loc->childCount; j++) {
            loc->size += loc->children[j].size;
        }
    }

end:
    DBC_SCRATCH_POP();
    return code;
}

static ErrorCode dbc_vkShaderIntrospectInputs(DBCVkSystem* system, const DBCCmdShaderCreate* data, SpvReflectShaderModule* module, DBCVkShader* shader) {
    DBC_SCRATCH_PUSH();
    ErrorCode code = ERR_SUCCESS;

    uint32_t inputCount;
    SpvReflectInterfaceVariable** interfaceVars;

    SpvReflectResult result = spvReflectEnumerateInputVariables(module, &inputCount, NULL);
    if (result != SPV_REFLECT_RESULT_SUCCESS) {
        code = dbc_spvErrToDBCErr(result);
        VK_ERROR(system, "Failed to get input variable count: {code}", code);
        goto end;
    }

    interfaceVars = dbc_alloc(dbc_scratchAllocator(), sizeof(*interfaceVars) * inputCount);
    if (!interfaceVars) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(system, "Failed to allocate input variable array: {code}", code);
        goto end;
    }

    #if DBC_DEBUG
    memset(interfaceVars, 0, sizeof(*interfaceVars) * inputCount);
    #endif

    result = spvReflectEnumerateInputVariables(module, &inputCount, interfaceVars);
    if (result != SPV_REFLECT_RESULT_SUCCESS) {
        code = dbc_spvErrToDBCErr(result);
        VK_ERROR(system, "Failed to enumerate input variables: {code}", code);
        goto end;
    }

    if (inputCount == 1) {
        if (dbc_strequal(interfaceVars[0]->name, "gl_VertexIndex")) {
            return ERR_SUCCESS;
        }
    }

    shader->inputCount = inputCount;
    shader->inputs = dbc_alloc(system->base.allocator, sizeof(*shader->inputs) * inputCount);
    if (!shader->inputs) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(system, "Failed to allocate input array: {code}", code);
        goto end;
    }

    memset(shader->inputs, 0, sizeof(*shader->inputs) * inputCount);

    size_t offset = 0;
    for (size_t i = 0; i < inputCount; i++) {
        DBCVkShaderLocation* loc = &shader->inputs[i];
        const SpvReflectInterfaceVariable* var = interfaceVars[i];

        dbc_strncpy(loc->name, var->name, arraylen(loc->name));

        switch (var->format) {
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
        offset += loc->size;

        loc->type = DBCVK_SHADER_LOCATION_INPUT;
        loc->as.input.location = var->location;
        loc->as.input.format = (VkFormat)var->format;

        try(dbc_shaderTypeInfoFromSpvInterface(var, &loc->varInfo)) {
            goto end;
        }
    }

end:
    DBC_SCRATCH_POP();
    return code;
}

static ErrorCode dbc_vkShaderIntrospectPushConstants(
    DBCVkSystem* system,
    const DBCCmdShaderCreate* data,
    const DBCShaderStage* stage,
    SpvReflectShaderModule* module,
    DBCVkShader* shader
) {
    DBC_SCRATCH_PUSH();

    ErrorCode code = ERR_SUCCESS;
    SpvReflectResult result = SPV_REFLECT_RESULT_SUCCESS;

    uint32_t pushConstantCount;
    SpvReflectBlockVariable** pushConstants;

    result = spvReflectEnumeratePushConstantBlocks(module, &pushConstantCount, NULL);
    if (result != SPV_REFLECT_RESULT_SUCCESS) {
        code = dbc_spvErrToDBCErr(result);
        VK_ERROR(system, "Failed to get push constant count: {code}", code);
        goto end;
    }

    if (pushConstantCount == 0) {
        goto end;
    }

    pushConstants = dbc_alloc(dbc_scratchAllocator(), sizeof(*pushConstants) * pushConstantCount);
    if (!pushConstants) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(system, "Failed to allocate push constant array: {code}", code);
        goto end;
    }

    result = spvReflectEnumeratePushConstantBlocks(module, &pushConstantCount, pushConstants);
    if (result != SPV_REFLECT_RESULT_SUCCESS) {
        code = dbc_spvErrToDBCErr(result);
        VK_ERROR(system, "Failed to enumerate push constants: {code}", code);
        goto end;
    }


    if (shader->pushConstantCount) {
        for (size_t i = 0; i < shader->pushConstantCount; i++) {
            const SpvReflectBlockVariable* var = pushConstants[i];

            bool found = false;
            for (size_t j = 0; j < shader->pushConstantCount; j++) {
                DBCVkShaderLocation* loc = &shader->pushConstants[j];

                if (dbc_strequal(loc->name, var->name)) {
                    found = true;

                    switch (stage->type) {
                        case DBC_SHADER_STAGE_NONE:
                            code = ERR_INVALID_STATE;
                            goto end;
                        case DBC_SHADER_STAGE_VERTEX:
                            loc->stages |= VK_SHADER_STAGE_VERTEX_BIT; break;
                        case DBC_SHADER_STAGE_FRAGMENT:
                            loc->stages |= VK_SHADER_STAGE_FRAGMENT_BIT; break;
                        case DBC_SHADER_STAGE_GEOMETRY:
                            loc->stages |= VK_SHADER_STAGE_GEOMETRY_BIT; break;
                        case DBC_SHADER_STAGE_TESSELLATION_CONTROL:
                            loc->stages |= VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT; break;
                        case DBC_SHADER_STAGE_TESSELLATION_EVAL:
                            loc->stages |= VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT; break;
                        case DBC_SHADER_STAGE_COMPUTE:
                            loc->stages |= VK_SHADER_STAGE_COMPUTE_BIT; break;
                        default:
                            code = ERR_UNHANDLED_CASE;
                            goto end;
                    }
                }
            }

            if (!found) {
                code = ERR_INVALID_STATE;
                VK_ERROR(system, "Push constant {char*} doesn't match a known push constant", var->name);
                goto end;
            }
        }
    }
    else {
        shader->pushConstantCount = pushConstantCount;
        shader->pushConstants = dbc_alloc(system->base.allocator, sizeof(*shader->pushConstants) * pushConstantCount);
        if (!shader->pushConstants) {
            code = ERR_ALLOC_FAIL;
            VK_ERROR(system, "Failed to allocate push constant array: {code}", code);
            goto end;
        }

        for (size_t i = 0; i < pushConstantCount; i++) {
            DBCVkShaderLocation* loc = &shader->pushConstants[i];
            SpvReflectBlockVariable* var = pushConstants[i];

            dbc_strncpy(loc->name, var->name, arraylen(loc->name));
            loc->size = var->size;
            loc->offset = var->offset;
            loc->type = DBCVK_SHADER_LOCATION_PUSH;

            try(dbc_vkShaderTypeInfoFromSpvBlock(var, &loc->varInfo)) {
                goto end;
            }

            switch (stage->type) {
                case DBC_SHADER_STAGE_NONE:
                    code = ERR_INVALID_STATE;
                    goto end;
                case DBC_SHADER_STAGE_VERTEX:
                    loc->stages |= VK_SHADER_STAGE_VERTEX_BIT; break;
                case DBC_SHADER_STAGE_FRAGMENT:
                    loc->stages |= VK_SHADER_STAGE_FRAGMENT_BIT; break;
                case DBC_SHADER_STAGE_GEOMETRY:
                    loc->stages |= VK_SHADER_STAGE_GEOMETRY_BIT; break;
                case DBC_SHADER_STAGE_TESSELLATION_CONTROL:
                    loc->stages |= VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT; break;
                case DBC_SHADER_STAGE_TESSELLATION_EVAL:
                    loc->stages |= VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT; break;
                case DBC_SHADER_STAGE_COMPUTE:
                    loc->stages |= VK_SHADER_STAGE_COMPUTE_BIT; break;
                default:
                    code = ERR_UNHANDLED_CASE;
                    goto end;
            }


            if (var->member_count > 0) {
                try(dbc_vkShaderIntrospectRecursiveMembers(system, data, stage, NULL, NULL, loc, module, NULL, NULL, var, shader)) {
                    goto end;
                }
            }
        }
    }

end:
    DBC_SCRATCH_POP();
    return code;
}

static ErrorCode dbc_vkShaderIntrospectStages(DBCVkSystem* system, const DBCCmdShaderCreate* data, DBCVkShader* shader) {
    ErrorCode code = ERR_SUCCESS;
    SpvReflectResult result = SPV_REFLECT_RESULT_SUCCESS;

    for (uint32_t i = 0; i < DBC_MAX_SHADER_STAGES; i++) {
        const DBCShaderStage* stage = &data->data.stages[i];

        if (stage->type == DBC_SHADER_STAGE_NONE) { break; }

        SpvReflectShaderModule module;

        result = spvReflectCreateShaderModule(stage->as.binary.len, stage->as.binary.data, &module);
        if (result != SPV_REFLECT_RESULT_SUCCESS) {
            code = dbc_spvErrToDBCErr(result);
            VK_ERROR(system, "Failed to create shader module: {code}", code);
            goto end;
        }

        if (stage->type == DBC_SHADER_STAGE_VERTEX) {
            try(dbc_vkShaderIntrospectInputs(system, data, &module, shader)) {
                VK_ERROR(system, "Failed to introspect vertex inputs: {code}", code);
                spvReflectDestroyShaderModule(&module);
                goto end;
            }
        }

        try(dbc_vkShaderIntrospectSets(system, data, stage, &module, shader)) {
            VK_ERROR(system, "Failed to introspect sets: {code}", code);
            spvReflectDestroyShaderModule(&module);
            goto end;
        }

        try(dbc_vkShaderIntrospectPushConstants(system, data, stage, &module, shader)) {
            VK_ERROR(system, "Failed to introspect push constants: {code}", code);
            spvReflectDestroyShaderModule(&module);
            goto end;
        }

        spvReflectDestroyShaderModule(&module);
    }

end:
    return code;
}

static ErrorCode dbc_vkShaderSpirvReflect(DBCVkSystem* system, const DBCCmdShaderCreate* data, DBCVkShader* shader) {
    ErrorCode code = ERR_SUCCESS;

    try(dbc_vkShaderIntrospectStages(system, data, shader)) {
        goto end;
    }

    for (size_t i = 0; i < shader->inputCount; i++) {
        shader->vertexStride += shader->inputs[i].size;
    }

end:
    return code;
}
#endif

static ErrorCode dbc_vkShaderLayoutReflect(DBCVkSystem* system, const DBCCmdShaderCreate* data, DBCVkShader* shader) {
    return ERR_NOT_IMPLEMENTED;
}


static ErrorCode dbc_vkShaderIntrospect(DBCVkSystem* system, const DBCCmdShaderCreate* data, DBCVkShader* shader) {
    const DBCRenderExtension* ext = data->extension;

    while (ext) {
        if (ext->type == DBC_RENDEXT_SHADER_LAYOUT) {
            return dbc_vkShaderLayoutReflect(system, data, shader);
        }

        ext = ext->next;
    }

    #if DBC_LIBRARY_SPIRV_REFLECT_PRESENT
    return dbc_vkShaderSpirvReflect(system, data, shader);
    #endif

    // TODO: write an introspection layer
    return ERR_NO_BACKEND;
}





static bool onlyOneInBitRange(uint32_t val, size_t start, size_t stop) {
    size_t count = 0;

    for(size_t i = start; i < stop; i++) {
        if (val & (1u << i)) { count++; }
    }

    return count == 1;
}

static ErrorCode validateShaderMetaData(const DBCShaderMetadata* data) {
    if (!onlyOneInBitRange(data->blendFlags, 1, 8)) { return ERR_INVALID_STATE; }

    bool depthFlags[] = {
        data->depthFlags & DBC_SHADER_DEPTH_FLAGS_TEST_LESS,
        data->depthFlags & DBC_SHADER_DEPTH_FLAGS_TEST_TRUE,
        data->depthFlags & DBC_SHADER_DEPTH_FLAGS_TEST_EQUAL,
        data->depthFlags & DBC_SHADER_DEPTH_FLAGS_TEST_GREATER,
        data->depthFlags & DBC_SHADER_DEPTH_FLAGS_TEST_NOT_EQUAL,
        data->depthFlags & DBC_SHADER_DEPTH_FLAGS_TEST_LESS_OR_EQUAL,
        data->depthFlags & DBC_SHADER_DEPTH_FLAGS_TEST_GREATER_OR_EQUAL,
        data->depthFlags & DBC_SHADER_DEPTH_FLAGS_TEST_FALSE
    };

    if (dbc_countBool(depthFlags) > 1) {
        return ERR_INVALID_STATE;
    }

    if (data->inputTopology > DBC_SHADER_INPUT_TOPO_PATCH_LIST) {
        return ERR_INVALID_STATE;
    }

    if (data->rasterMode > DBC_SHADER_RASTER_POINT) {
        return ERR_INVALID_STATE;
    }

    if (data->cullMode > DBC_SHADER_CULL_BACK) {
        return ERR_INVALID_STATE;
    }

    bool blendCheckks[] = {
        data->srcAlpha > DBC_SHADER_BLEND_FACTOR_ONE_MINUS_SRC1_ALPHA,
        data->dstAlpha > DBC_SHADER_BLEND_FACTOR_ONE_MINUS_SRC1_ALPHA,
        data->srcColor > DBC_SHADER_BLEND_FACTOR_ONE_MINUS_SRC1_ALPHA,
        data->dstColor > DBC_SHADER_BLEND_FACTOR_ONE_MINUS_SRC1_ALPHA,
    };

    if (dbc_anyBool(blendCheckks)) {
        return ERR_INVALID_STATE;
    }

    return ERR_SUCCESS;
}


static void mergeShaderMeta(DBCShaderMetadata* dst, const DBCShaderMetadata* src) {
    if (src->inputTopology != DBC_SHADER_INPUT_TOPO_NONE) {
        dst->inputTopology = src->inputTopology;
    }

    if (src->depthFlags != DBC_SHADER_DEPTH_FLAGS_NONE) {
        dst->depthFlags = src->depthFlags;
    }

    if (src->blendFlags != DBC_SHADER_BLEND_FLAGS_NONE) {
        dst->blendFlags = src->blendFlags;
    }

    if (src->srcColor != DBC_SHADER_BLEND_FACTOR_NONE) {
        dst->srcColor = src->srcColor;
    }

    if (src->dstColor != DBC_SHADER_BLEND_FACTOR_NONE) {
        dst->dstColor = src->dstColor;
    }

    if (src->srcAlpha != DBC_SHADER_BLEND_FACTOR_NONE) {
        dst->srcAlpha = src->srcAlpha;
    }

    if (src->dstAlpha != DBC_SHADER_BLEND_FACTOR_NONE) {
        dst->dstAlpha = src->dstAlpha;
    }

    if (src->cullMode != DBC_SHADER_CULL_NONE) {
        dst->cullMode = src->cullMode;
    }

    if (src->rasterMode != DBC_SHADER_RASTER_NONE) {
        dst->rasterMode = src->rasterMode;
    }
}

/** Sets default values in the shader's metadata, respecting
 * any custom values set
 * @param data The metadata to default
 */
static void defaultShaderMeta(DBCShaderMetadata* data) {
    if (data->inputTopology != DBC_SHADER_INPUT_TOPO_NONE) {
        data->inputTopology = DBC_SHADER_INPUT_TOPO_TRIANGLE_LIST;
    }

    if (data->depthFlags == DBC_SHADER_DEPTH_FLAGS_NONE) {
        data->depthFlags = DBC_SHADER_DEPTH_FLAGS_ENABLED | DBC_SHADER_DEPTH_FLAGS_TEST_LESS;
    }
    else {
        bool depthFlags[] = {
            data->depthFlags & DBC_SHADER_DEPTH_FLAGS_TEST_LESS,
            data->depthFlags & DBC_SHADER_DEPTH_FLAGS_TEST_TRUE,
            data->depthFlags & DBC_SHADER_DEPTH_FLAGS_TEST_EQUAL,
            data->depthFlags & DBC_SHADER_DEPTH_FLAGS_TEST_GREATER,
            data->depthFlags & DBC_SHADER_DEPTH_FLAGS_TEST_NOT_EQUAL,
            data->depthFlags & DBC_SHADER_DEPTH_FLAGS_TEST_LESS_OR_EQUAL,
            data->depthFlags & DBC_SHADER_DEPTH_FLAGS_TEST_GREATER_OR_EQUAL,
            data->depthFlags & DBC_SHADER_DEPTH_FLAGS_TEST_FALSE
        };

        if (data->depthFlags & DBC_SHADER_DEPTH_FLAGS_ENABLED && !dbc_anyBool(depthFlags)) {
            data->depthFlags |= DBC_SHADER_DEPTH_FLAGS_TEST_LESS;
        }
    }

    if (data->blendFlags == DBC_SHADER_BLEND_FLAGS_NONE) {
        data->blendFlags = DBC_SHADER_BLEND_FLAGS_ENABLED | DBC_SHADER_BLEND_FLAGS_OP_ADD;
    }

    if (data->srcColor == DBC_SHADER_BLEND_FACTOR_NONE) {
        data->srcColor = DBC_SHADER_BLEND_FACTOR_SRC_ALPHA;
    }

    if (data->dstColor == DBC_SHADER_BLEND_FACTOR_NONE) {
        data->dstColor = DBC_SHADER_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    }

    if (data->srcAlpha == DBC_SHADER_BLEND_FACTOR_NONE) {
        data->srcAlpha = DBC_SHADER_BLEND_FACTOR_ONE;
    }

    if (data->dstAlpha == DBC_SHADER_BLEND_FACTOR_NONE) {
        data->dstAlpha = DBC_SHADER_BLEND_FACTOR_ZERO;
    }

    if (data->cullMode == DBC_SHADER_CULL_NONE) {
        data->cullMode = DBC_SHADER_CULL_BACK;
    }

    if (data->rasterMode == DBC_SHADER_RASTER_NONE) {
        data->rasterMode = DBC_SHADER_RASTER_FILL;
    }
}


static ErrorCode blendFlagsToBlendOp(DBCShaderBlendFlags flags, VkBlendOp* opOut) {
    uint32_t mask = 0;
    uint32_t count = 0;
    for(size_t i = 1; i < 5; i++) {
        mask |= (1u << i);
        if (flags & (1u << i)) { count++; }
    }

    if (count > 1) { return ERR_INVALID_STATE; }

    switch(mask & flags) {
        default: return ERR_INVALID_STATE;
        case 0: break;
        case DBC_SHADER_BLEND_FLAGS_OP_ADD: *opOut = VK_BLEND_OP_ADD; break;
        case DBC_SHADER_BLEND_FLAGS_OP_SUB: *opOut = VK_BLEND_OP_SUBTRACT; break;
        case DBC_SHADER_BLEND_FLAGS_OP_SUB_REVERSE: *opOut = VK_BLEND_OP_REVERSE_SUBTRACT; break;
        case DBC_SHADER_BLEND_FLAGS_OP_MIN: *opOut = VK_BLEND_OP_MIN; break;
        case DBC_SHADER_BLEND_FLAGS_OP_MAX: *opOut = VK_BLEND_OP_MAX; break;
    }

    return ERR_SUCCESS;
}


static ErrorCode dbc_vkShaderMakePipelineLayout(DBCVkSystem* system, const DBCCmdShaderCreate* data, DBCVkShader* shader) {
    ErrorCode code = ERR_SUCCESS;
    VkResult result = VK_SUCCESS;

    DBC_SCRATCH_PUSH();

    VkPipelineLayoutCreateInfo pipelineLayoutInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
    };

    size_t descCount = 0;
    for (size_t i = 0; i < arraylen(shader->sets); i++) {
        if (shader->sets[i].type != DBCVK_SHADER_LOCATION_NONE) { descCount++; }
    }

    if (descCount) {
        size_t highest = 0;
        size_t created = 0;

        for (size_t i = 0; i < arraylen(shader->sets) && created < descCount; i++) {
            DBCVkShaderLocation* set = &shader->sets[i];

            highest = i;

            VkDescriptorSetLayoutCreateInfo setLayoutInfo = {
                .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
            };

            if (set->type == DBCVK_SHADER_LOCATION_NONE) {
                result = vkCreateDescriptorSetLayout(system->device, &setLayoutInfo, system->cpuAllocator, &shader->descriptorLayouts[i]);
                if (result != VK_SUCCESS) {
                    code = dbc_vkErrToDBCErr(result);
                    VK_ERROR(system, "Failed to create descriptor set layout: {code}", code);
                    goto end;
                }

                continue;
            }

            VkDescriptorSetLayoutBinding* bindings = dbc_alloc(dbc_scratchAllocator(), set->childCount * sizeof(VkDescriptorSetLayoutBinding));
            if (!bindings) {
                code = ERR_ALLOC_FAIL;
                VK_ERROR(system, "Failed to allocate descriptor set layout bindings: {code}", code);
                goto end;
            }

            memset(bindings, 0, set->childCount * sizeof(*bindings));

            for (size_t j = 0; j < set->childCount; j++) {
                DBCVkShaderLocation* bind = &set->children[j];

                DBC_ASSERT(bind->stages != 0, "No shader stages for set {uint32_t}, binding {uint32_t}", set->as.set.id, bind->as.binding.id);

                bindings[j].binding = bind->as.binding.id;
                bindings[j].descriptorType = bind->as.binding.type;
                bindings[j].descriptorCount = bind->as.binding.descriptorCount;
                bindings[j].stageFlags = bind->stages;
            }

            setLayoutInfo.bindingCount = set->childCount;
            setLayoutInfo.pBindings = bindings;

            result = vkCreateDescriptorSetLayout(system->device, &setLayoutInfo, system->cpuAllocator, &shader->descriptorLayouts[i]);
            if (result != VK_SUCCESS) {
                code = dbc_vkErrToDBCErr(result);
                VK_ERROR(system, "Failed to create descriptor set layout: {code}", code);
                goto end;
            }

            created++;
        }

        pipelineLayoutInfo.setLayoutCount = highest + 1;
        pipelineLayoutInfo.pSetLayouts = shader->descriptorLayouts;
    }

    if (shader->pushConstantCount) {
        VkPushConstantRange* ranges = dbc_alloc(dbc_scratchAllocator(), shader->pushConstantCount * sizeof(*ranges));
        if (!ranges) {
            code = ERR_ALLOC_FAIL;
            VK_ERROR(system, "Failed to allocate push constant ranges: {code}", code);
            goto end;
        }

        for (size_t i = 0; i < shader->pushConstantCount; i++) {
            const DBCVkShaderLocation* loc = &shader->pushConstants[i];

            ranges[i].offset = loc->offset;
            ranges[i].size = loc->size;
            ranges[i].stageFlags = loc->stages;
        }

        pipelineLayoutInfo.pushConstantRangeCount = shader->pushConstantCount;
        pipelineLayoutInfo.pPushConstantRanges = ranges;
    }

    result = vkCreatePipelineLayout(system->device, &pipelineLayoutInfo, system->cpuAllocator, &shader->layout);
    if (result != VK_SUCCESS) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(system, "Failed to create pipeline layout: {code}", code);
        goto end;
    }

end:
    DBC_SCRATCH_POP();
    return code;
}


static void dbc_wordSubslice(strview* dst, const strview* src) {
    *dst = *src;
    dst->len = 0;
    while (dst->len < src->len && !dbc_isWhitespace(dst->data[dst->len])) { dst->len++; }
}

ErrorCode dbc_vkShaderParseTopology(DBCVkSystem* system, strview* contents, DBCShaderMetadata* data) {
    static const char* values[] = {
        "NONE",
        "POINT_LIST",
        "LINE_LIST",
        "LINE_STRIP",
        "TRIANGLE_LIST",
        "TRIANGLE_STRIP",
        "TRIANGLE_FAN",
        "LINE_LIST_WITH_ADJACENCY",
        "LINE_STRIP_WITH_ADJACENCY",
        "TRIANGLE_LIST_WITH_ADJACENCY",
        "TRIANGLE_STRIP_WITH_ADJACENCY",
        "PATCH_LIST",
    };

    while (!dbc_strviewEmpty(*contents) && (dbc_isWhitespace(contents->data[0]) || contents->data[0] == '=')) {
        dbc_strviewAdvanceChar(contents);
    }

    for (size_t i = 0; i < arraylen(values); i++) {
        size_t nameLen = dbc_strlen(values[i]);

        if (dbc_strnequal(contents, values[i], nameLen)) {
            data->inputTopology = i;
            dbc_strviewAdvanceBy(contents, nameLen);
            return ERR_SUCCESS;
        }
    }

    strview word;
    dbc_wordSubslice(&word, contents);

    VK_ERROR(system, "Invalid input topology: {strview*}", &word);

    return ERR_NO_MATCH;
}

ErrorCode dbc_vkShaderParseDepthTest(DBCVkSystem* system, strview* contents, DBCShaderMetadata* data) {
    while (!dbc_strviewEmpty(*contents) && (dbc_isWhitespace(contents->data[0]) || contents->data[0] == '=')) {
        dbc_strviewAdvanceChar(contents);
    }

    if (dbc_strnequal(contents, "FALSE", 5)) {
        data->depthFlags |= DBC_SHADER_DEPTH_FLAGS_DISABLED;
        dbc_strviewAdvanceBy(contents, 5);
        return ERR_SUCCESS;
    }
    else {
        VK_ERROR(system, "Parser doesn't yet implement depth test specification");
        return ERR_NOT_IMPLEMENTED;
    }
}

ErrorCode dbc_vkShaderParseDepthWrite(DBCVkSystem* system, strview* contents, DBCShaderMetadata* data) {
    while (!dbc_strviewEmpty(*contents) && (dbc_isWhitespace(contents->data[0]) || contents->data[0] == '=')) {
        dbc_strviewAdvanceChar(contents);
    }

    if (dbc_strnequal(contents, "FALSE", 5)) {
        data->depthFlags |= DBC_SHADER_DEPTH_FLAGS_NO_WRITE;
        dbc_strviewAdvanceBy(contents, 5);
        return ERR_SUCCESS;
    }
    else if (!dbc_strnequal(contents, "TRUE", 4)) {
        strview word;
        dbc_wordSubslice(&word, contents);

        VK_ERROR(system, "Invalid depth write setting: {strview*}", &word);

        return ERR_PARSE_FAIL;
    }

    return ERR_SUCCESS;
}


typedef struct {
    const char* tag;
    ErrorCode (*func)(DBCVkSystem* system, strview* contents, DBCShaderMetadata* data);
} DBCVkMetadataCommand;

DBCVkMetadataCommand metaParsers[] = {
    { "TOPOLOGY", dbc_vkShaderParseTopology },
    { "DEPTH_TEST", dbc_vkShaderParseDepthTest },
    { "DEPTH_WRITE", dbc_vkShaderParseDepthWrite }
};

static ErrorCode dbc_vkShaderReadEmbeddedMetadata(DBCVkSystem* system, const DBCCmdShaderCreate* data, DBCShaderMetadata* meta) {
    DBC_SCRATCH_PUSH();
    ErrorCode code = ERR_SUCCESS;

    DBCShaderMetadata readData = {0};

    for (size_t i = 0; i < arraylen(data->data.stages); i++) {
        const DBCShaderStage* stage = &data->data.stages[i];

        if (stage->type == DBC_SHADER_STAGE_NONE || stage->language == DBC_SHADER_LANG_SPV) { continue; }

        strview text = stage->as.text;

        while (!dbc_strviewEmpty(text)) {
            if (dbc_strnequal(&text, "@DBC", 4) || dbc_strnequal(&text, "@dbc", 4)) {
                dbc_strviewAdvanceBy(&text, 4);
                while (dbc_isWhitespace(text.data[0])) { dbc_strviewAdvanceChar(&text); }

                for (size_t j = 0; j < arraylen(metaParsers); j++) {
                    size_t commandLen = dbc_strlen(metaParsers[j].tag);

                    if (dbc_strnequal(&text, metaParsers[j].tag, commandLen)) {
                        dbc_strviewAdvanceBy(&text, commandLen);
                        try(metaParsers[j].func(system, &text, &readData)) {
                            goto end;
                        }

                        break;
                    }
                }
            }
            else {
                dbc_strviewAdvanceChar(&text);
            }
        }
    }

end:
    if (code == ERR_SUCCESS) {
        mergeShaderMeta(meta, &readData);
    }

    DBC_SCRATCH_POP();
    return ERR_SUCCESS;
}

static ErrorCode dbc_vkShaderMakePipeline(DBCVkSystem* system, const DBCCmdShaderCreate* data, DBCVkShader* shader) {
    DBC_SCRATCH_PUSH();

    ErrorCode code = ERR_SUCCESS;
    VkResult result = VK_SUCCESS;

    const DBCShaderStage* stages = data->data.stages;
    size_t stageCount = 0;

    for (size_t i = 0; i < DBC_MAX_SHADER_STAGES; i++) {
        if (stages[i].type == DBC_SHADER_STAGE_NONE) { break; }
        stageCount++;
    }

    if (stageCount == 0) {
        code = ERR_INVALID_STATE;
        VK_ERROR(system, "No shader stages");
        goto end;
    }

    VkShaderModule* modules = dbc_alloc(dbc_scratchAllocator(), stageCount * sizeof(*modules));
    if (!modules) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(system, "Failed to allocate shader modules: {code}", code);
        goto end;
    }

    VkPipelineShaderStageCreateInfo* stageInfos = dbc_alloc(dbc_scratchAllocator(), stageCount * sizeof(*stageInfos));
    if (!stageInfos) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(system, "Failed to allocate shader stages: {code}", code);
        goto end;
    }

    size_t moduleCount = 0;
    for (size_t i = 0; i < stageCount; i++) {
        VkShaderModuleCreateInfo moduleInfo = {
            .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
            .codeSize = stages[i].as.binary.len,
            .pCode = (uint32_t*)stages[i].as.binary.data,
        };

        result = vkCreateShaderModule(system->device, &moduleInfo, system->cpuAllocator, &modules[i]);
        if (result != VK_SUCCESS) {
            code = dbc_vkErrToDBCErr(result);
            VK_ERROR(system, "Failed to create shader module: {code}", code);
            goto end;
        }

        moduleCount++;

        stageInfos[i] = (VkPipelineShaderStageCreateInfo) {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .module = modules[i],
            .pName = "main",
        };

        switch(stages[i].type) {
            case DBC_SHADER_STAGE_VERTEX: stageInfos[i].stage = VK_SHADER_STAGE_VERTEX_BIT; break;
            case DBC_SHADER_STAGE_FRAGMENT: stageInfos[i].stage = VK_SHADER_STAGE_FRAGMENT_BIT; break;
            case DBC_SHADER_STAGE_COMPUTE: stageInfos[i].stage = VK_SHADER_STAGE_COMPUTE_BIT; break;
            case DBC_SHADER_STAGE_GEOMETRY: stageInfos[i].stage = VK_SHADER_STAGE_GEOMETRY_BIT; break;
            case DBC_SHADER_STAGE_TESSELLATION_EVAL: stageInfos[i].stage = VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT; break;
            case DBC_SHADER_STAGE_TESSELLATION_CONTROL: stageInfos[i].stage = VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT; break;
            default:
                VK_ERROR(system, "Supplied command has invalid stage type at index {size_t}", i);
                code = ERR_ILLEGAL_PARAMS;
                goto end;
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
        VkVertexInputAttributeDescription* attributes = dbc_alloc(dbc_scratchAllocator(), shader->inputCount * sizeof(*attributes));
        if (!attributes) {
            code = ERR_ALLOC_FAIL;
            VK_ERROR(system, "Failed to allocate vertex input attributes: {code}", code);
            goto end;
        }

        for (size_t i = 0; i < shader->inputCount; i++) {
            attributes[i] = (VkVertexInputAttributeDescription) {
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
        .topology = shader->meta.inputTopology - 1,
        .primitiveRestartEnable = VK_FALSE
    };

    VkPipelineViewportStateCreateInfo viewportState = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1,
        .scissorCount = 1
    };

    VkPipelineRasterizationStateCreateInfo rasterizer = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .depthClampEnable = VK_FALSE,
        .lineWidth = shader->meta.lineWidth == 0 ? 1.0f : shader->meta.lineWidth,
        .frontFace = VK_FRONT_FACE_CLOCKWISE,
        .polygonMode = shader->meta.rasterMode - 1,
    };

    switch (shader->meta.cullMode) {
        case DBC_SHADER_CULL_NONE:
        case DBC_SHADER_CULL_OFF:
            rasterizer.cullMode = VK_CULL_MODE_NONE; break;
        case DBC_SHADER_CULL_FRONT: rasterizer.cullMode = VK_CULL_MODE_FRONT_BIT; break;
        case DBC_SHADER_CULL_BACK: rasterizer.cullMode = VK_CULL_MODE_BACK_BIT; break;
    }

    VkPipelineMultisampleStateCreateInfo multisampling = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .sampleShadingEnable = VK_FALSE,
        .rasterizationSamples = 1,
    };

    VkPipelineColorBlendAttachmentState colorBlendAttachment = {
        .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
        .blendEnable = shader->meta.blendFlags & DBC_SHADER_BLEND_FLAGS_ENABLED ? VK_TRUE : VK_FALSE,
        .srcAlphaBlendFactor = shader->meta.srcAlpha - 1,
        .dstAlphaBlendFactor = shader->meta.dstAlpha - 1,
        .srcColorBlendFactor = shader->meta.srcColor - 1,
        .dstColorBlendFactor = shader->meta.dstColor - 1,
    };

    if (colorBlendAttachment.blendEnable == VK_TRUE) {
        if ((code = blendFlagsToBlendOp(shader->meta.blendFlags, &colorBlendAttachment.colorBlendOp))) {
            goto end;
        }

        colorBlendAttachment.alphaBlendOp = colorBlendAttachment.colorBlendOp;
    }

    VkPipelineColorBlendStateCreateInfo colorBlending = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .logicOpEnable = VK_FALSE,
        .attachmentCount = 1,
        .pAttachments = &colorBlendAttachment
    };

    VkPipelineRenderingCreateInfoKHR renderingInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
        .colorAttachmentCount = 1,
        .pColorAttachmentFormats = &system->renderSources[0].framebuffers[0].formats[0], // Assumes the format of the first frame of the first source is good enough for everything
    };

    VkGraphicsPipelineCreateInfo pipelineInfo = {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .stageCount = stageCount,
        .pStages = stageInfos,
        .pVertexInputState = &vertexInputInfo,
        .pInputAssemblyState = &inputAssembly,
        .pViewportState = &viewportState,
        .pRasterizationState = &rasterizer,
        .pMultisampleState = &multisampling,
        .pColorBlendState = &colorBlending,
        .pDynamicState = &dynamicState,
        .layout = shader->layout,
        .renderPass = dbc_vkExtIsDeviceExtensionSupported(system->extensions, VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME) ? VK_NULL_HANDLE : VK_NULL_HANDLE, // TODO: put this in once render passes are implemented
        .pNext = dbc_vkExtIsDeviceExtensionSupported(system->extensions, VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME) ? &renderingInfo : NULL
    };

    result = vkCreateGraphicsPipelines(system->device, VK_NULL_HANDLE, 1, &pipelineInfo, system->cpuAllocator, &shader->pipeline);
    if (result != VK_SUCCESS) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(system, "Failed to create graphics pipeline: {code}", code);
        goto end;
    }

end:
    if (modules) {
        for (size_t i = 0; i < moduleCount; i++) {
            vkDestroyShaderModule(system->device, modules[i], system->cpuAllocator);
        }
    }

    DBC_SCRATCH_POP();
    return code;
}


ErrorCode dbc_vkShaderInit(DBCVkSystem* system, const DBCCmdShaderCreate* baseData, DBCVkShader* shader) {
    DBC_SCRATCH_PUSH();

    ErrorCode code = ERR_SUCCESS;

    memset(shader, 0, sizeof(*shader));

    bool containsSource = false;
    for (size_t i = 0; i < DBC_MAX_SHADER_STAGES; i++) {
        const DBCShaderStage* stage = &baseData->data.stages[i];
        if (stage->type != DBC_SHADER_STAGE_NONE && stage->language != DBC_SHADER_LANG_SPV) {
            containsSource = true;
            break;
        }
    }

    DBCCmdShaderCreate compiledData = {0};
    const DBCCmdShaderCreate* data = baseData;

    if (containsSource) {
        compiledData.extension = baseData->extension;
        compiledData.type = baseData->type;
        compiledData.data.metadata = baseData->data.metadata;

        for (size_t i = 0; i < DBC_MAX_SHADER_STAGES; i++) {
            const DBCShaderStage* stage = &baseData->data.stages[i];

            if (stage->type == DBC_SHADER_STAGE_NONE) { break; }

            switch (stage->language) {
                case DBC_SHADER_LANG_SPV: {
                    compiledData.data.stages[i] = *stage;
                } break;
                case DBC_SHADER_LANG_GLSL: {
                    if (!dbc_glslToSPIRVCompilerAvailable()) {
                        VK_ERROR(system, "GLSL to SPIRV compiler not available");
                        code = ERR_NO_COMPILER;
                        goto end;
                    }

                    GLSLContext glslctx = {
                        .allocator = dbc_scratchAllocator(),
                    };

                    DBCOptSPIRVResult result = dbc_glslCompileToSPIRV(stage->as.text, stage->type, &glslctx);
                    if (!result.valid) {
                        VK_ERROR(system, "GLSL compiler failed: {code}", result.code);
                        code = result.code;
                        goto end;
                    }

                    compiledData.data.stages[i] = (DBCShaderStage){
                        .type = stage->type,
                        .language = DBC_SHADER_LANG_SPV,
                        .as.binary = {
                            .data = result.value.spirv,
                            .len = result.value.spirvLen
                        }
                    };
                } break;
                default:
                    code = ERR_UNSUPPORTED_SHADER_LANG;
                    goto end;
            }
        }

        data = &compiledData;
    }


    try(dbc_vkShaderIntrospect(system, data, shader)) {
        goto end;
    }

    shader->meta = data->data.metadata; // priority 1, directly provided data
    dbc_vkShaderReadEmbeddedMetadata(system, baseData, &shader->meta); // priority 2, any inline data
    defaultShaderMeta(&shader->meta); // priority 3, default values

    try(validateShaderMetaData(&shader->meta)) {
        VK_ERROR(system, "Invalid shader metadata: {code}", code);
        goto end;
    }

    try(dbc_vkShaderMakePipelineLayout(system, data, shader)) {
        VK_ERROR(system, "Failed to make pipeline layout: {code}", code);
        goto end;
    }

    try(dbc_vkShaderMakePipeline(system, data, shader)) {
        VK_ERROR(system, "Failed to make pipeline: {code}", code);
        goto end;
    }

end:
    DBC_SCRATCH_POP();
    return code;
}

void dbc_vkShaderFreeLocation(DBCVkSystem* system, DBCVkShaderLocation* loc) {
    for (size_t i = 0; i < loc->childCount; i++) {
        dbc_vkShaderFreeLocation(system, &loc->children[i]);
    }

    dbc_free(system->base.allocator, loc);
}

void dbc_vkShaderDeinit(DBCVkSystem* system, DBCVkShader* shader) {
    for (size_t i = 0; i < shader->inputCount; i++) {
        dbc_vkShaderFreeLocation(system, &shader->inputs[i]);
    }

    for (size_t i = 0; i < shader->pushConstantCount; i++) {
        dbc_vkShaderFreeLocation(system, &shader->pushConstants[i]);
    }

    dbc_free(system->base.allocator, shader->inputs);
    dbc_free(system->base.allocator, shader->pushConstants);

    for (size_t i = 0; i < arraylen(shader->sets); i++) {
        if (shader->sets[i].type != DBCVK_SHADER_LOCATION_NONE) {
            dbc_vkShaderFreeLocation(system, &shader->sets[i]);
            vkDestroyDescriptorSetLayout(system->device, shader->descriptorLayouts[i], system->cpuAllocator);
        }
    }

    if (shader->pipeline) {
        vkDestroyPipeline(system->device, shader->pipeline, system->cpuAllocator);
    }

    if (shader->layout) {
        vkDestroyPipelineLayout(system->device, shader->layout, system->cpuAllocator);
    }
}
