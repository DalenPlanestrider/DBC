#include "dbc/render/vulkan/vkshader.h"
#include "dbc/render/vulkan/vksystem.h"
#include "dbc/render/vulkan/vkshader_layouts.h"
#include "dbc/render/vulkan/vksource.h"

#include "dbc/format/glsl.h"


ErrorCode dbc_vkShaderIntrospect(DBCVkSystem* system, DBCVkShader* shader, const DBCCmdShaderCreate* data);
void dbc_vkShaderDestroyIntrospectionData(DBCVkShader* shader);

typedef struct IntrospectContext {
    DBCVkSystem* system;
    DBCVkShader* shader;
    const DBCCmdShaderCreate* cmd;
    DBCAllocator* allocator;

    uint32_t stageIndex;
    SpvReflectShaderModule module;

    uint32_t setIndex;
    SpvReflectDescriptorSet** descriptorSets;

    SpvReflectDescriptorBinding* binding;
    DBCVkShaderLocation* bindingLoc;

    SpvReflectBlockVariable* var;
    DBCVkShaderLocation* varLoc;
} IntrospectContext;


const char* dbc_vkShaderPushInterfaceFlagName(DBCVkShaderPushInterfaceFlags flags) {
    switch(flags) {
        case DBCVK_SHADER_PUSH_INTERFACE_NONE: return "DBCVK_SHADER_PUSH_INTERFACE_NONE";
        case DBCVK_SHADER_PUSH_INTERFACE_TRANSFORM: return "DBCVK_SHADER_PUSH_INTERFACE_TRANSFORM";
        case DBCVK_SHADER_PUSH_INTERFACE_MESH: return "DBCVK_SHADER_PUSH_INTERFACE_MESH";
        case DBCVK_SHADER_PUSH_INTERFACE_COLOR: return "DBCVK_SHADER_PUSH_INTERFACE_COLOR";
        case DBCVK_SHADER_PUSH_INTERFACE_EXTENT_SCREEN: return "DBCVK_SHADER_PUSH_INTERFACE_EXTENT_SCREEN";
        case DBCVK_SHADER_PUSH_INTERFACE_EXTENT_TEX: return "DBCVK_SHADER_PUSH_INTERFACE_EXTENT_TEX";
        case DBCVK_SHADER_PUSH_INTERFACE_FLAGS_TEX: return "DBCVK_SHADER_PUSH_INTERFACE_FLAGS_TEX";
        case DBCVK_SHADER_PUSH_INTERFACE_INSTANCE_COUNT: return "DBCVK_SHADER_PUSH_INTERFACE_INSTANCE_COUNT";
        case DBCVK_SHADER_PUSH_INTERFACE_MAX: return "DBCVK_SHADER_PUSH_INTERFACE_MAX";
        default: return "Unknown interface flag";
    }
}


static ErrorCode dbc_shaderTypeInfoFromSpvBlock(DBCAllocator* a, const SpvReflectBlockVariable* block, DBCVkShaderVarInfo* infoOut) {
    ErrorCode code = ERR_SUCCESS;

    DBCVkShaderVarInfo varInfo = {};

    for(size_t i = 0; i < sizeof(SpvReflectTypeFlags) * 8; i++) {
        SpvReflectTypeFlags flag = (1 << i);

        if (flag & block->type_description->type_flags) {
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
    if (!code) { *infoOut = varInfo; }
    return code;
}

static ErrorCode dbc_shaderTypeInfoFromSpvBinding(DBCAllocator* a, const SpvReflectDescriptorBinding* binding, DBCVkShaderVarInfo* infoOut) {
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

#define uintNamed(var, vname) \
    ( \
        dbc_strequalCToC((var)->name, vname) && \
        (var)->varInfo.typeFlags == DBCVK_SHADER_VAR_FLAG_INT && \
        !(var)->varInfo.numeric.signedness && \
        (var)->varInfo.numeric.width == 32 \
    )

static bool dbc_vkShaderLocationLayoutEquivalent(const DBCVkShaderLocation* loc1, const DBCVkShaderLocation* loc2) {
    bool flags[] = {
        loc1->type != loc2->type,
        loc1->childCount != loc2->childCount,
        loc1->size != loc2->size,
        loc1->offset != loc2->offset,
        loc1->varInfo.typeFlags != loc2->varInfo.typeFlags,
        loc1->varInfo.numeric.width != loc2->varInfo.numeric.width,
        loc1->varInfo.numeric.signedness != loc2->varInfo.numeric.signedness,
        (loc1->varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_ARRAY && loc1->varInfo.arrayLength != loc2->varInfo.arrayLength),
        (loc1->varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_VECTOR && loc1->varInfo.vector.components != loc2->varInfo.vector.components),
        (loc1->varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_MATRIX && (loc1->varInfo.matrix.columns != loc2->varInfo.matrix.columns || loc1->varInfo.matrix.rows != loc2->varInfo.matrix.rows)),
        loc1->type == DBCVK_SHADER_LOCATION_SET && loc1->as.set.id != loc2->as.set.id,
        loc1->type == DBCVK_SHADER_LOCATION_BINDING && loc1->as.binding.id != loc2->as.binding.id,
    };

    if (dbc_anyBool(flags)) { return false; }

    for(size_t i = 0; i < loc1->childCount; i++) {
        if (!dbc_vkShaderLocationLayoutEquivalent(&loc1->children[i], &loc2->children[i])) { return false; }
    }

    return true;
}

static void __printloc(const DBCVkShaderLocation* loc, uint32_t depth) {
    if (loc->type == DBCVK_SHADER_LOCATION_NONE) {
        DBC_INFO("{indent}NONETYPE LOCATION!!!!", depth);
    }
    else if (loc->type == DBCVK_SHADER_LOCATION_SET) {
        DBC_INFO("{indent}Set {uint32_t}", depth, loc->as.set.id);
    }
    else if (loc->type == DBCVK_SHADER_LOCATION_BINDING) {
        DBC_INFO("{indent}Binding {uint32_t} {char*} {char*}", depth, loc->as.binding.id, loc->varInfo.typeName, loc->name);
    }
    else if (loc->type == DBCVK_SHADER_LOCATION_INPUT) {
    }
    else if (loc->type == DBCVK_SHADER_LOCATION_PUSH) {
    }
    else if (loc->type == DBCVK_SHADER_LOCATION_MEMBER) {
        DBC_INFO("{indent}{char*} {char*} (size: {size_t}, offset: {size_t})",
            depth,
            loc->varInfo.typeName,
            loc->name,
            loc->size,
            loc->offset
        );
    }

    for(size_t i = 0; i < loc->childCount; i++) { __printloc(&loc->children[i], depth + 1); }
}

static void dbc_vkDumpShaderLayout(const DBCVkShaderLocation* loc) {
    __printloc(loc, 0);
}

static ErrorCode dbc_vkShaderVerifyGlobalSet(DBCVkSystem* system, DBCVkShader* shader) {
    /*
    const DBCVkShaderLocation* location = &shader->descriptorSets[DBCVK_SHADER_GLOBAL_SET_INDEX];

    if (location->type == DBCVK_SHADER_LOCATION_NONE) { return ERR_SUCCESS; }
    if (location->type != DBCVK_SHADER_LOCATION_SET) {
        VK_ERROR(system->vklog, "Shader has invalid data for set {uint32_t}", DBCVK_SHADER_GLOBAL_SET_INDEX);
        return ERR_INVALID_STATE;
    }

    if (!dbc_vkShaderLocationLayoutEquivalent(&globalLayout.layout, location)) {
        VK_ERROR(system->vklog, "Shader has invalid set 0 binding 0. If used, it must be \nlayout(set = 0, binding = 0) uniform Global \\{\n\tfloat time;\n\tfloat delta;\n\tuint frame;\n}");
        return ERR_PARSE_FAIL;
    }
    else {
        shader->interface |= DBCVK_SHADER_INTERFACE_GLOBAL;
        return ERR_SUCCESS;
    }
    */

    return ERR_SUCCESS;
}

static ErrorCode dbc_vkShaderVerifyPassSet(DBCVkSystem* system, DBCVkShader* shader) {
    /*
    const DBCVkShaderLocation* location = &shader->descriptorSets[DBCVK_SHADER_PASS_SET_INDEX];

    if (location->type == DBCVK_SHADER_LOCATION_NONE) { return ERR_SUCCESS; }
    if (location->type != DBCVK_SHADER_LOCATION_SET) {
        VK_ERROR(system->vklog, "Shader has invalid data for set {uint32_t}", DBCVK_SHADER_PASS_SET_INDEX);
        return ERR_INVALID_STATE;
    }

    if (!dbc_vkShaderLocationLayoutEquivalent(&passLayout.layout, location)) {
        VK_ERROR(system->vklog, "Shader has invalid set 1 binding 0. If used, it must be \nlayout(set = 1, binding = 0) uniform Pass \\{\n\tuint attachmentFlags;\n\tuint drawingTo;\n\tmat4 view;\n\tmat4 projection;\n\tmat4 screenspace;\n\tvec3 resolution;\n}");
        return ERR_PARSE_FAIL;
    }
    else {
        shader->interface |= DBCVK_SHADER_INTERFACE_PASS;
        return ERR_SUCCESS;
    }
    */

    return ERR_SUCCESS;
}

static ErrorCode dbc_vkShaderVerifyMaterialLayout(DBCVkSystem* system, DBCVkShader* shader) {
    /*
    const DBCVkShaderLocation* location = &shader->descriptorSets[DBCVK_SHADER_MATERIAL_SET_INDEX];

    if (location->type == DBCVK_SHADER_LOCATION_NONE) { return ERR_SUCCESS; }
    if (location->type != DBCVK_SHADER_LOCATION_SET) {
        VK_ERROR(system->vklog, "Shader has invalid data for set {uint32_t}", DBCVK_SHADER_MATERIAL_SET_INDEX);
        return ERR_INVALID_STATE;
    }

    for(size_t i = 0; i < location->childCount; i++) {
        const DBCVkShaderLocation* bind = &location->children[i];

        if (bind->type != DBCVK_SHADER_LOCATION_BINDING) { return ERR_INVALID_STATE; }

        switch(bind->as.binding.id) {
            case 0:
                shader->interface |= DBCVK_SHADER_INTERFACE_MATERIAL_UBO;
                continue; // The 0th binding has no required layout
            case 1: {
                bool anyFound = false;

                for(size_t j = 0; j < materialTextureLayoutCount; j++) {
                    if (dbc_vkShaderLocationLayoutEquivalent(bind, &materialTextureLayouts[j].layout)) {
                        anyFound = true;
                        break;
                    }
                }

                if (!anyFound) {
                    VK_ERROR(system->vklog, "Shader uses set 2 binding 1, but doesn't match any of the required layouts for that binding");
                    return ERR_PARSE_FAIL;
                }
                break;
            }
            default:
                VK_ERROR(system->vklog, "Shader uses set 2 binding {uint32_t}, which is not a known binding for set 2", bind->as.binding.id);
        }
    }
    */
    return ERR_SUCCESS;
}

static ErrorCode dbc_vkShaderVerifyObjectSingleLayouts(DBCVkSystem* system, const DBCVkShaderLocation* location, DBCVkShader* shader) {
    /*
    if (!(location->varInfo.typeFlags & DBCVK_SHADER_VAR_FLAG_STRUCT)) { return ERR_PARSE_FAIL; }

    for(size_t i = 0; i < objectLayoutCount; i++) {
        if (dbc_vkShaderLocationLayoutEquivalent(location, &objectLayouts[i].layout)) {
            VK_VERBOSE(system->vklog, "Shader {uint32_t} [{char*}] matched object layout {uint32_t} [{strview}]", shader->handle, shader->debugName, i, objectLayouts[i].name);
            return ERR_SUCCESS;
        }
    }

    VK_ERROR(system->vklog, "Shader {uint32_t} [{char*}] uses the Object set/push constant, but does not match any known layout for it", shader->handle, shader->debugName);
    return ERR_PARSE_FAIL;
    */
    return ERR_SUCCESS;
}

static ErrorCode dbc_vkShaderVerifyObjectSet(DBCVkSystem* system, DBCVkShader* shader) {
    const DBCVkShaderLocation* location = &shader->descriptorSets[DBCVK_SHADER_OBJECT_SET_INDEX];

    if (location->type == DBCVK_SHADER_LOCATION_NONE) { return ERR_SUCCESS; }
    if (location->type != DBCVK_SHADER_LOCATION_SET) {
        VK_ERROR(system->vklog, "Shader has invalid data for set {uint32_t}", DBCVK_SHADER_OBJECT_SET_INDEX);
        return ERR_INVALID_STATE;
    }

    if (location->as.set.id != DBCVK_SHADER_OBJECT_SET_INDEX) {
        VK_ERROR(system->vklog, "Shader has invalid data for set {uint32_t}", DBCVK_SHADER_OBJECT_SET_INDEX);
        return ERR_INVALID_STATE;
    }

    ErrorCode code;

    if ((code = dbc_vkShaderVerifyObjectSingleLayouts(system, location, shader))) {
        VK_ERROR(system->vklog, "Failed to match against single object layouts: {code}", code);
        return code;
    }

    return ERR_SUCCESS;
}

static ErrorCode dbc_vkShaderVerifyPushes(DBCVkSystem* system, DBCVkShader* shader) {
    if (shader->pushConstantCount == 0) { return ERR_SUCCESS; }

    if (shader->pushConstantCount > 1) {
        VK_ERROR(system->vklog, "Shader {uint32_t} [{char*}] has >1 push constant block, not allowed", shader->handle, shader->assetTag);
        return ERR_PARSE_FAIL;
    }

    const DBCVkShaderLocation fields[] = {
        {
            .name = "transform",
            .type = DBCVK_SHADER_LOCATION_MEMBER,
            .size = sizeof(mat4),
            .varInfo = {
                .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT | DBCVK_SHADER_VAR_FLAG_MATRIX,
                .numeric = { .signedness = true, .width = 32 },
                .matrix = { .columns = 4, .rows = 4 }
            }
        },
        {
            .name = "mesh",
            .type = DBCVK_SHADER_LOCATION_MEMBER,
            .size = sizeof(mat4),
            .varInfo = {
                .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT | DBCVK_SHADER_VAR_FLAG_MATRIX,
                .numeric = { .signedness = true, .width = 32 },
                .matrix = { .columns = 4, .rows = 4 }
            }
        },
        {
            .name = "color",
            .type = DBCVK_SHADER_LOCATION_MEMBER,
            .size = sizeof(vec4),
            .varInfo = {
                .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT | DBCVK_SHADER_VAR_FLAG_VECTOR,
                .numeric = { .signedness = true, .width = 32 },
                .vector = { .components = 4 }
            }
        },
        {
            .name = "screenExtent",
            .type = DBCVK_SHADER_LOCATION_MEMBER,
            .size = sizeof(vec4),
            .varInfo = {
                .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT | DBCVK_SHADER_VAR_FLAG_VECTOR,
                .numeric = { .signedness = true, .width = 32 },
                .vector = { .components = 4 }
            }
        },
        {
            .name = "texExtent",
            .type = DBCVK_SHADER_LOCATION_MEMBER,
            .size = sizeof(vec4),
            .varInfo = {
                .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT | DBCVK_SHADER_VAR_FLAG_VECTOR,
                .numeric = { .signedness = true, .width = 32 },
                .vector = { .components = 4 }
            }
        },
        {
            .name = "texFlags",
            .type = DBCVK_SHADER_LOCATION_MEMBER,
            .size = sizeof(uint32_t),
            .varInfo = {
                .typeFlags = DBCVK_SHADER_VAR_FLAG_INT,
                .numeric = { .signedness = false, .width = 32 },
            }
        },
        {
            .name = "instanceCount",
            .type = DBCVK_SHADER_LOCATION_MEMBER,
            .size = sizeof(uint32_t),
            .varInfo = {
                .typeFlags = DBCVK_SHADER_VAR_FLAG_INT,
                .numeric = { .signedness = false, .width = 32 },
            }
        },
        {
            .name = "texSliceParams",
            .type = DBCVK_SHADER_LOCATION_MEMBER,
            .size = sizeof(vec4),
            .varInfo = {
                .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT | DBCVK_SHADER_VAR_FLAG_VECTOR,
                .numeric = { .signedness = true, .width = 32 },
                .vector = { .components = 4 }
            }
        },
        {
            .name = "coordSliceParams",
            .type = DBCVK_SHADER_LOCATION_MEMBER,
            .size = sizeof(vec4),
            .varInfo = {
                .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT | DBCVK_SHADER_VAR_FLAG_VECTOR,
                .numeric = { .signedness = true, .width = 32 },
                .vector = { .components = 4 }
            }
        },
    };

    static_assert(arraylen(fields) == DBCVK_SHADER_PUSH_FLAG_COUNT, "Missing a field name for a push flag");

    const DBCVkShaderLocation* push = &shader->pushConstants[0];

    for(size_t i = 0; i < push->childCount; i++) {
        const DBCVkShaderLocation* child = &push->children[i];

        ssize_t idx = -1;

        for(ssize_t j = 0; j < arraylen(fields); j++) {
            if (dbc_strequalCToC(child->name, fields[j].name)) {
                idx = j;
                break;
            }
        }

        if (idx == -1) {
            VK_ERROR(system->vklog, "Shader {uint32_t} [{char*}] has unrecognized push field {char*}", shader->handle, shader->assetTag, child->name);
            return ERR_PARSE_FAIL;
        }

        uint64_t mask = ~((1ull << idx) - 1);

        if ((shader->pushInterface & mask) != 0) {
            VK_ERROR(system->vklog, "Shader {uint32_t} [{char*}] uses recognized field {char*}, but it appears in the wrong order", shader->handle, shader->assetTag, child->name);
            return ERR_PARSE_FAIL;
        }

        shader->pushInterface |= (1ull << idx);
        shader->pushBlockSize += fields[idx].size;
    }

    if (shader->pushBlockSize > system->physicalDeviceInfo.properties.limits.maxPushConstantsSize) {
        VK_ERROR(system->vklog, "Shader {uint32_t} [{char*}] has {size_t} bytes of push constant, but this GPU only supports {uint32_t} bytes", shader->handle, shader->assetTag, shader->pushBlockSize, system->physicalDeviceInfo.properties.limits.maxPushConstantsSize);
        return ERR_INSUFFICIENT_SPACE;
    }
    else if (shader->pushBlockSize > 128) {
        VK_WARN(system->vklog, "Shader {uint32_t} [{char*}] has push block size >128 ({uint32_t} bytes) - works on this GPU, but not guaranteed to work on all devices", shader->handle, shader->assetTag, shader->pushBlockSize);
    }


    shader->interface |= DBCVK_SHADER_INTERFACE_MATERIAL_PUSH_CONSTANTS;
    return ERR_SUCCESS;
}

#undef uintNamed
#undef intNamed

static void recurseFreeLocation(DBCAllocator* a, DBCVkShaderLocation* loc);

static ErrorCode dbc_vkShaderIntrospectMembers(IntrospectContext* ctx) {
    ErrorCode code;

    SpvReflectBlockVariable* var = ctx->var;
    DBCVkShaderLocation* varLoc = ctx->varLoc;

    varLoc->childCount = var->member_count;

    if (!((varLoc->children = dbc_alloc(ctx->allocator, varLoc->childCount * sizeof(DBCVkShaderLocation))))) {
        return ERR_ALLOC_FAIL;
    }

    memset(varLoc->children, 0, varLoc->childCount * sizeof(DBCVkShaderLocation));

    for(size_t i = 0; i < var->member_count; i++) {
        SpvReflectBlockVariable* childvar = &var->members[i];
        DBCVkShaderLocation* loc = &varLoc->children[i];

        dbc_strncpyC(loc->name, childvar->name, DBCVK_SHADER_MAX_STRING);
        loc->size = childvar->size;
        loc->offset = childvar->absolute_offset;
        loc->type = DBCVK_SHADER_LOCATION_MEMBER;

        if ((code = dbc_shaderTypeInfoFromSpvBlock(ctx->system->base.allocator, childvar, &loc->varInfo))) {
            return code;
        }

        if (childvar->member_count > 0) {
            var = childvar;
            varLoc = loc;

            if ((code = dbc_vkShaderIntrospectMembers(ctx))) {
                VK_ERROR(ctx->system->vklog, "Failed to introspect recursive members: {code}", code);
                return code;
            }
        }
    }

    return ERR_SUCCESS;
}

static ErrorCode dbc_vkShaderIntrospectPushConstants(IntrospectContext* ctx) {
    uint32_t pushCount;
    SpvReflectResult result;
    ErrorCode code = ERR_SUCCESS;

    if ((result = spvReflectEnumeratePushConstantBlocks(&ctx->module, &pushCount, NULL))) {
        code = dbc_spvErrToDBCErr(result);
        VK_ERROR(ctx->system->vklog, "Failed to enumerate push constant blocks: {code}", code);
        goto end;
    }

    if (pushCount == 0) { return ERR_SUCCESS; }
    if (pushCount > 1) {
        VK_ERROR(ctx->system->vklog, "Shader has more than one push constant block: {code}", code);
        return ERR_PARSE_FAIL;
    }

    SpvReflectBlockVariable** pushVars = dbc_alloc(dbc_scratchAllocator(), pushCount * sizeof(SpvReflectBlockVariable*));
    if (!pushVars) { code = ERR_ALLOC_FAIL; goto end; }

    if ((result = spvReflectEnumeratePushConstantBlocks(&ctx->module, &pushCount, pushVars))) {
        code = dbc_spvErrToDBCErr(result);
        VK_ERROR(ctx->system->vklog, "Failed to enumerate push constant blocks: {code}", code);
        goto end;
    }

    DBCVkShaderLocation baseLoc = {0};

    bool created = false;
    if (ctx->shader->pushConstantCount == 0) {
        if (!((ctx->shader->pushConstants = dbc_alloc(ctx->allocator, pushCount * sizeof(DBCVkShaderLocation))))) {
            code = ERR_ALLOC_FAIL;
            goto end;
        }

        memset(ctx->shader->pushConstants, 0, pushCount * sizeof(DBCVkShaderLocation));
        ctx->shader->pushConstantCount = pushCount;
        created = true;
    }


    for(size_t i = 0; i < pushCount; i++) {
        DBCVkShaderLocation* loc = &baseLoc;
        SpvReflectBlockVariable* push = pushVars[i];

        dbc_strncpyC(loc->name, push->name, DBCVK_SHADER_MAX_STRING);
        loc->size = push->size;
        loc->offset = push->offset;
        loc->type = DBCVK_SHADER_LOCATION_PUSH;

        if ((code = dbc_shaderTypeInfoFromSpvBlock(ctx->allocator, push, &loc->varInfo))) {
            goto end;
        }

        VkShaderStageFlags stageFlags;

        switch(ctx->cmd->data.stages[ctx->stageIndex].type) {
            case DBC_SHADER_STAGE_NONE:
                VK_ERROR(ctx->system->vklog, "Shader stage has invalid type during introspection");
                code = ERR_INVALID_STATE;
                goto end;
            case DBC_SHADER_STAGE_VERTEX:
                stageFlags = VK_SHADER_STAGE_VERTEX_BIT; break;
            case DBC_SHADER_STAGE_FRAGMENT:
                stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT; break;
            case DBC_SHADER_STAGE_GEOMETRY:
                stageFlags = VK_SHADER_STAGE_GEOMETRY_BIT; break;
            case DBC_SHADER_STAGE_TESSELLATION_CONTROL:
                stageFlags = VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT; break;
            case DBC_SHADER_STAGE_TESSELLATION_EVAL:
                stageFlags = VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT; break;
            case DBC_SHADER_STAGE_COMPUTE:
                stageFlags = VK_SHADER_STAGE_COMPUTE_BIT; break;
            default:
                code = ERR_UNHANDLED_CASE;
                goto end;
        }

        loc->stages = stageFlags;

        if (push->member_count > 0) {
            ctx->var = push;
            ctx->varLoc = loc;

            if ((code = dbc_vkShaderIntrospectMembers(ctx))) {
                VK_ERROR(ctx->system->vklog, "Failed to introspect shader push block members: {code}", code);
                goto end;
            }
        }

        if (created) {
            memcpy(&ctx->shader->pushConstants[0], &baseLoc, sizeof(baseLoc));
        }
        else {
            if (!dbc_vkShaderLocationLayoutEquivalent(&ctx->shader->pushConstants[0], loc)) {
                VK_ERROR(ctx->system->vklog, "Shader has push constant block that occurs in multiple stages, and don't match layout");
                recurseFreeLocation(ctx->allocator, &baseLoc);
                code = ERR_PARSE_FAIL;
                goto end;
            }

            ctx->shader->pushConstants[0].stages |= stageFlags;
            recurseFreeLocation(ctx->allocator, &baseLoc);
        }
    }

end:
    return code;
}

static ErrorCode dbc_vkShaderIntrospectBindingMembers(IntrospectContext* ctx) {
    ErrorCode code;

    SpvReflectDescriptorBinding* binding = ctx->binding;
    DBCVkShaderLocation* bindingLoc = ctx->bindingLoc;

    bindingLoc->childCount = binding->block.member_count;

    size_t arrayBytes = bindingLoc->childCount * sizeof(DBCVkShaderLocation);
    if (!((bindingLoc->children = dbc_alloc(ctx->allocator, arrayBytes)))) {
        return ERR_ALLOC_FAIL;
    }

    memset(bindingLoc->children, 0, arrayBytes);

    for(size_t i = 0; i < binding->block.member_count; i++) {
        SpvReflectBlockVariable* var = &binding->block.members[i];
        DBCVkShaderLocation* loc = &bindingLoc->children[i];

        dbc_strncpyC(loc->name, var->name, DBCVK_SHADER_MAX_STRING);
        loc->size = var->size;
        loc->offset = var->absolute_offset;
        loc->type = DBCVK_SHADER_LOCATION_MEMBER;

        if ((code = dbc_shaderTypeInfoFromSpvBlock(ctx->system->base.allocator, var, &loc->varInfo))) {
            return code;
        }

        if (var->member_count > 0) {
            ctx->var = var;
            ctx->varLoc = loc;

            if ((code = dbc_vkShaderIntrospectMembers(ctx))) { return code; }
        }
    }

    return ERR_SUCCESS;
}

static ErrorCode dbc_vkShaderIntrospectBinding(IntrospectContext* ctx) {
    ErrorCode code = ERR_SUCCESS;

    SpvReflectDescriptorSet* set = ctx->descriptorSets[ctx->setIndex];
    DBCVkShaderLocation* setLoc = &ctx->shader->descriptorSets[set->set];

    setLoc->childCount = set->binding_count;

    if (!((setLoc->children = dbc_alloc(ctx->allocator, set->binding_count * sizeof(DBCVkShaderLocation))))) {
        return ERR_ALLOC_FAIL;
    }

    for(size_t i = 0; i < set->binding_count; i++) {
        SpvReflectDescriptorBinding* binding = set->bindings[i];
        DBCVkShaderLocation* loc = &setLoc->children[i];

        memset(loc, 0, sizeof(*loc));

        if ((code = dbc_shaderTypeInfoFromSpvBinding(ctx->system->base.allocator, binding, &loc->varInfo))) { return code; }

        dbc_strncpyC(loc->name, binding->name, DBCVK_SHADER_MAX_STRING);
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
                VK_ERROR(ctx->system->vklog, "Multi-dimensional arrays in shaders not supported");
                return ERR_PARSE_FAIL;
            }

            loc->as.binding.descriptorCount = binding->block.array.dims[0];
        }
        else {
            loc->as.binding.descriptorCount = 1;
        }

        switch(ctx->cmd->data.stages[ctx->stageIndex].type) {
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
            default: return ERR_UNHANDLED_CASE;
        }

        if (binding->block.member_count > 0) {
            ctx->binding = binding;
            ctx->bindingLoc = loc;

            if ((code = dbc_vkShaderIntrospectBindingMembers(ctx))) { return code; }
        }

    }

    return ERR_SUCCESS;
}

static ErrorCode dbc_vkShaderIntrospectSets(IntrospectContext* ctx) {
    uint32_t setCount;
    SpvReflectResult result;

    if ((result = spvReflectEnumerateDescriptorSets(&ctx->module, &setCount, NULL)))  {
        return dbc_spvErrToDBCErr(result);
    }

    if (setCount == 0) { return ERR_SUCCESS; }

    bool setOOB = false;
    if (setCount > DBCVK_SHADER_MAX_DESCRIPTOR_SETS) { setOOB = true; }

    ctx->descriptorSets = dbc_alloc(dbc_scratchAllocator(), setCount * sizeof(*ctx->descriptorSets));
    if (!ctx->descriptorSets) { return ERR_ALLOC_FAIL; }

    if ((result = spvReflectEnumerateDescriptorSets(&ctx->module, &setCount, ctx->descriptorSets))) {
        return dbc_spvErrToDBCErr(result);
    }

    for(size_t i = 0; i < setCount; i++) {
        if (ctx->descriptorSets[i]->set >= DBCVK_SHADER_MAX_DESCRIPTOR_SETS) {
            setOOB = true;
            break;
        }
    }

    if (setOOB) {
        VK_ERROR(ctx->system->vklog, "Shader uses descriptor sets greater than {uint32_t}, the maximum allowed", (uint32_t)(DBCVK_SHADER_MAX_DESCRIPTOR_SETS - 1));
        return ERR_PARSE_FAIL;
    }

    ErrorCode code;
    for(size_t i = 0; i < setCount; i++) {
        ctx->setIndex = i;
        SpvReflectDescriptorSet* set = ctx->descriptorSets[i];

        if (set->set >= DBCVK_SHADER_MAX_DESCRIPTOR_SETS) {
            VK_ERROR(ctx->system->vklog, "Shader uses descriptor set {uint32_}, but the max allowed is {uint32_t}", set->set, (uint32_t)DBCVK_SHADER_MAX_DESCRIPTOR_SETS);
            return ERR_INSUFFICIENT_SPACE;
        }

        DBCVkShaderLocation* loc = &ctx->shader->descriptorSets[set->set];

        switch(ctx->cmd->data.stages[ctx->stageIndex].type) {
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
            default: return ERR_UNHANDLED_CASE;
        }


        // Set already accounted for
        if (loc->type != DBCVK_SHADER_LOCATION_NONE) {
            continue;
        }

        memset(loc->name, 0, DBCVK_SHADER_MAX_STRING);
        loc->offset = 0;
        loc->size = 0;
        loc->type = DBCVK_SHADER_LOCATION_SET;
        loc->as.set.id = set->set;
        ctx->shader->descriptorSetCount++;

        if ((code = dbc_vkShaderIntrospectBinding(ctx))) { return code; }

        for(size_t j = 0; j < loc->childCount; j++) {
            loc->size += loc->children[j].size;
        }
    }


    return ERR_SUCCESS;
}

static ErrorCode dbc_vkShaderIntrospectInputs(IntrospectContext* ctx) {
    uint32_t inputCount;
    SpvReflectResult result;

    if ((result = spvReflectEnumerateInputVariables(&ctx->module, &inputCount, NULL))) {
        return dbc_spvErrToDBCErr(result);
    }

    if (inputCount == 0) { return ERR_SUCCESS; }

    SpvReflectInterfaceVariable** interfaceVariables = dbc_alloc(dbc_scratchAllocator(), inputCount * sizeof(SpvReflectInterfaceVariable*));
    if ((result = spvReflectEnumerateInputVariables(&ctx->module, &inputCount, interfaceVariables))) {
        return dbc_spvErrToDBCErr(result);
    }

    if (inputCount == 1) {
        if (dbc_strequalCToC(interfaceVariables[0]->name, "gl_VertexIndex")) {
            return ERR_SUCCESS;
        }
    }

    ctx->shader->inputCount = inputCount;
    if (!((ctx->shader->inputs = dbc_alloc(ctx->allocator, inputCount * sizeof(*ctx->shader->inputs))))) {
        return ERR_ALLOC_FAIL;
    }

    size_t offset = 0;
    for(size_t i = 0; i < inputCount; i++) {
        DBCVkShaderLocation* loc = &ctx->shader->inputs[i];
        const SpvReflectInterfaceVariable* var = interfaceVariables[i];

        memset(loc, 0, sizeof(*loc));

        dbc_strncpyC(loc->name, var->name, DBCVK_SHADER_MAX_STRING);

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
        loc->type = DBCVK_SHADER_LOCATION_INPUT;

        offset += loc->size;

        loc->as.input.location = var->location;
        loc->as.input.format = (VkFormat)var->format; // compatible enums
    }

    return ERR_SUCCESS;
}

static ErrorCode dbc_vkShaderIntrospectStage(IntrospectContext* ctx) {
    SpvReflectResult result;
    ErrorCode code;

    const DBCShaderStage* stage = &ctx->cmd->data.stages[ctx->stageIndex];

    if ((result = spvReflectCreateShaderModule(stage->as.binary.len, stage->as.binary.data, &ctx->module))) {
        code = dbc_spvErrToDBCErr(result);
        VK_ERROR(ctx->system->vklog, "Failed to create spv module: {code} - {spvresult}", code, result);
        goto end;
    }

    if (stage->type == DBC_SHADER_STAGE_VERTEX) {
        if ((code = dbc_vkShaderIntrospectInputs(ctx))) {
            VK_ERROR(ctx->system->vklog, "Failed to introspect shader {uint32_t} [{char*}] inputs: {code}", ctx->shader->handle, ctx->shader->assetTag, code);
            goto end;
        }
    }

    if ((code = dbc_vkShaderIntrospectSets(ctx))) {
        VK_ERROR(ctx->system->vklog, "Failed to introspect shader {uint32_t} [{char*}] sets: {code}", ctx->shader->handle, ctx->shader->assetTag, code);
        goto end;
    }

    if ((code = dbc_vkShaderIntrospectPushConstants(ctx))) {
        VK_ERROR(ctx->system->vklog, "Failed to introspect shader {uint32_t} [{char*}] push constants: {code}", ctx->shader->handle, ctx->shader->assetTag, code);
        return code;
    }

end:
    spvReflectDestroyShaderModule(&ctx->module);
    return code;
}

static ErrorCode dbc_vkShaderIntrospectStages(IntrospectContext* ctx) {
    ErrorCode code;

    for(uint32_t i = 0; i < DBC_MAX_SHADER_STAGES; i++) {
        if (ctx->cmd->data.stages[i].type == DBC_SHADER_STAGE_NONE) { break; }

        ctx->stageIndex = i;
        if ((code = dbc_vkShaderIntrospectStage(ctx))) {
            VK_ERROR(ctx->system->vklog, "Shader {uint32_t} [{char*}] stage {uint32_t} introspection failed: {code}", ctx->shader->handle, ctx->shader->assetTag, i, code);
            return code;
        }
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_vkShaderIntrospect(DBCVkSystem* system, DBCVkShader* shader, const DBCCmdShaderCreate* data) {
    ErrorCode code;
    DBC_SCRATCH_PUSH();

    IntrospectContext ctx = {
        .system = system,
        .shader = shader,
        .cmd = data,
        .allocator = system->base.allocator
    };

    if ((code = dbc_vkShaderIntrospectStages(&ctx))) { goto end; }

    for(size_t i = 0; i < DBCVK_SHADER_MAX_DESCRIPTOR_SETS; i++) {
        ErrorCode (*verifier)(DBCVkSystem*, DBCVkShader*) = NULL;

        switch(i) {
            case DBCVK_SHADER_GLOBAL_SET_INDEX: verifier = dbc_vkShaderVerifyGlobalSet; break;
            case DBCVK_SHADER_PASS_SET_INDEX: verifier = dbc_vkShaderVerifyPassSet; break;
            case DBCVK_SHADER_MATERIAL_SET_INDEX: verifier = dbc_vkShaderVerifyMaterialLayout; break;
            case DBCVK_SHADER_OBJECT_SET_INDEX: verifier = dbc_vkShaderVerifyObjectSet; break;
            default: break;
        }

        if ((code = verifier(system, shader))) {
            goto end;
        }
    }

    if (shader->pushConstantCount > 0) {
        if ((code = dbc_vkShaderVerifyPushes(system, shader))) {
            goto end;
        }
    }

    for(size_t i = 0; i < shader->inputCount; i++) {
        shader->vertexStride += shader->inputs[i].size;
    }

    if (shader->inputCount > 0) {
        shader->requirements |= DBCVK_SHADER_REQUIREMENTS_MESH;
    }

    if (shader->descriptorSetCount > 0) {
        if (shader->descriptorSets[DBCVK_SHADER_GLOBAL_SET_INDEX].type == DBCVK_SHADER_LOCATION_SET) {
            shader->requirements |= DBCVK_SHADER_REQUIREMENTS_GLOBAL;
        }

        if (shader->descriptorSets[DBCVK_SHADER_PASS_SET_INDEX].type == DBCVK_SHADER_LOCATION_SET) {
            shader->requirements |= DBCVK_SHADER_REQUIREMENTS_PASS;
        }

        if (shader->descriptorSets[DBCVK_SHADER_MATERIAL_SET_INDEX].type == DBCVK_SHADER_LOCATION_SET) {
            DBCVkShaderLocation* set = &shader->descriptorSets[DBCVK_SHADER_MATERIAL_SET_INDEX];

            if (set->childCount > 0) {
                shader->requirements |= DBCVK_SHADER_REQUIREMENTS_MATERIAL;
            }

            if (set->childCount > 1) {
                shader->requirements |= DBCVK_SHADER_REQUIREMENTS_TEXTURE;
            }

        }

        if (shader->descriptorSets[DBCVK_SHADER_OBJECT_SET_INDEX].type == DBCVK_SHADER_LOCATION_SET) {
            shader->requirements |= DBCVK_SHADER_REQUIREMENTS_OBJECT;
        }
    }

    if (shader->pushConstantCount > 0) {
        shader->requirements |= DBCVK_SHADER_REQUIREMENTS_PUSH;
    }

end:
    if (code) {
        dbc_vkShaderDestroyIntrospectionData(shader);
    }

    DBC_SCRATCH_POP();
    return code;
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
    if (!onlyOneInBitRange(data->depthFlags, 1, 8)) { return ERR_INVALID_STATE; }

    return ERR_SUCCESS;
}

/** Sets default values in the shader's metadata, respecting
 * any custom values set
 * @param data The metadata to default
 */
static void defaultShaderMeta(DBCShaderMetadata* data) {
    if (data->inputTopology == DBC_SHADER_INPUT_TOPO_NONE) {
        data->inputTopology = DBC_SHADER_INPUT_TOPO_TRIANGLE_LIST;
    }

    if (data->depthFlags == DBC_SHADER_DEPTH_FLAGS_NONE) {
        data->depthFlags = DBC_SHADER_DEPTH_FLAGS_ENABLED | DBC_SHADER_DEPTH_FLAGS_TEST_LESS;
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

static ErrorCode dbc_vkShaderMakePipelineLayout(DBCVkSystem* system, DBCVkShader* shader) {
    ErrorCode code = ERR_SUCCESS;
    VkResult result;

    DBC_SCRATCH_PUSH();

     VkPipelineLayoutCreateInfo pipelineLayoutInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
    };

    if (shader->descriptorSetCount > 0) {
        for(size_t i = 0; i < DBCVK_SHADER_MAX_DESCRIPTOR_SETS; i++) {
            DBCVkShaderLocation* set = &shader->descriptorSets[i];

            VkDescriptorSetLayoutCreateInfo descLayoutInfo = {
                .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
            };

            if (set->type == DBCVK_SHADER_LOCATION_NONE) {
                if ((result = vkCreateDescriptorSetLayout(system->device, &descLayoutInfo, system->cpuAllocator, &shader->descriptorLayouts[i]))) {
                    code = dbc_vkErrToDBCErr(result);
                    VK_ERROR(system->vklog, "Failed to create shader dummy descriptor set layout: {vkresult} {code}", result, code);
                    goto end;
                }

                continue;
            }

            shader->descriptorLayoutCount++;
            VkDescriptorSetLayoutBinding* bindings;

            if (!((bindings = dbc_alloc(dbc_scratchAllocator(), set->childCount * sizeof(VkDescriptorSetLayoutBinding))))) {
                code = ERR_ALLOC_FAIL;
                goto end;
            }

            memset(bindings, 0, set->childCount * sizeof(*bindings));

            for(size_t j = 0; j < set->childCount; j++) {
                DBCVkShaderLocation* bind = &set->children[j];

                DBC_ASSERT(bind->stages != 0, "No shader stages set on binding {size_t}", j);

                bindings[j].binding = bind->as.binding.id;
                bindings[j].descriptorType = bind->as.binding.type;
                bindings[j].descriptorCount = bind->as.binding.descriptorCount;
                //bindings[j].stageFlags = bind->stages;
                // Actually, it only needs to be a superset, so for ease of binding:
                bindings[j].stageFlags = VK_SHADER_STAGE_ALL;
            }

            descLayoutInfo.bindingCount = set->childCount;
            descLayoutInfo.pBindings = bindings;

            if ((result = vkCreateDescriptorSetLayout(system->device, &descLayoutInfo, system->cpuAllocator, &shader->descriptorLayouts[i]))) {
                code = dbc_vkErrToDBCErr(result);
                VK_ERROR(system->vklog, "Failed to create shader descriptor set layout: {vkresult} {code}", result, code);
                goto end;
            }
        }

        size_t highest = 0;
        for(size_t i = 0; i < DBCVK_SHADER_MAX_DESCRIPTOR_SETS; i++) {
            if (shader->descriptorLayouts[i] != VK_NULL_HANDLE) { highest = i; }
        }

        pipelineLayoutInfo.pSetLayouts = shader->descriptorLayouts;
        pipelineLayoutInfo.setLayoutCount = highest;
    }

    if (shader->pushConstantCount > 0) {
        VkPushConstantRange* ranges = dbc_alloc(dbc_scratchAllocator(), shader->pushConstantCount * sizeof(VkPushConstantRange));
        if (!ranges) { code = ERR_ALLOC_FAIL; goto end; }

        for(size_t i = 0; i < shader->pushConstantCount; i++) {
            ranges[i] = (VkPushConstantRange){
                .stageFlags = VK_SHADER_STAGE_ALL,
                .offset = shader->pushConstants[i].offset,
                .size = shader->pushConstants[i].size
            };
        }

        pipelineLayoutInfo.pushConstantRangeCount = shader->pushConstantCount;
        pipelineLayoutInfo.pPushConstantRanges = ranges;
    }

    if ((result = vkCreatePipelineLayout(system->device, &pipelineLayoutInfo, system->cpuAllocator, &shader->layout))) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(system->vklog, "Failed to create shader pipeline layout: {vkresult} {code}", result, code);
        goto end;
    }

end:
    DBC_SCRATCH_POP();
    return code;
}

static ErrorCode dbc_vkShaderMakePipeline(DBCVkSystem* system, DBCVkShader* shader, const DBCCmdShaderCreate* cmd) {
    ErrorCode code = ERR_SUCCESS;
    VkResult result;

    DBC_SCRATCH_PUSH();

    const DBCShaderMetadata* metadata = &cmd->data.metadata;
    try(validateShaderMetaData(metadata)) {
        VK_ERROR(system->vklog, "Shader has invalid metadata");
        goto end;
    }


    const DBCShaderStage* stages = cmd->data.stages;
    size_t stageCount = 0;

    for (size_t i = 0; i < DBC_MAX_SHADER_STAGES; i++) {
        if (cmd->data.stages[i].type == DBC_SHADER_STAGE_NONE) { break; }
        stageCount++;
    }

    if (stageCount == 0) {
        VK_ERROR(system->vklog, "Shader has no stages");
        code = ERR_INVALID_STATE;
        goto end;
    }

    size_t moduleCount = 0;
    VkShaderModule* modules = dbc_alloc(dbc_scratchAllocator(), stageCount * sizeof(VkShaderModule));
    if (!modules) { code = ERR_ALLOC_FAIL; goto end; }

    VkPipelineShaderStageCreateInfo* pipelineStages = dbc_alloc(dbc_scratchAllocator(), stageCount * sizeof(VkPipelineShaderStageCreateInfo));
    if (!pipelineStages) { code = ERR_ALLOC_FAIL; goto end; }

    for(size_t i = 0; i < stageCount; i++) {
        VkShaderModuleCreateInfo createInfo = {
            .sType =  VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
            .codeSize = stages[i].as.binary.len,
            .pCode = stages[i].as.binary.data
        };

        if ((result = vkCreateShaderModule(system->device, &createInfo, system->cpuAllocator, &modules[i])) != VK_SUCCESS) {
            code = dbc_vkErrToDBCErr(result);
            VK_ERROR(system->vklog, "Failed to create shader module: {vkresult} {code}", result, code);
            goto end;
        }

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
                VK_ERROR(system->vklog, "Supplied command has invalid stage type at index {size_t}", i);
                code = ERR_ILLEGAL_PARAMS;
                goto end;
        }

        moduleCount++;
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
        if (!attributes) { code = ERR_ALLOC_FAIL; goto end; }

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

    if (metadata->inputTopology > DBC_SHADER_INPUT_TOPO_PATCH_LIST) {
        VK_ERROR(system->vklog, "Unknown input topology for shader {uint32_t} [{char*}]", shader->handle, shader->assetTag);
        goto end;
    }

    VkPipelineInputAssemblyStateCreateInfo inputAssembly = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = metadata->inputTopology - 1,
        .primitiveRestartEnable = VK_FALSE
    };

    VkPipelineViewportStateCreateInfo viewportState = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1,
        .scissorCount = 1
    };

    if (metadata->rasterMode > DBC_SHADER_RASTER_POINT) {
        VK_ERROR(system->vklog, "Unknown raster mode for shader {uint32_t} [{char*}]", shader->handle, shader->assetTag);
        goto end;
    }

    VkPipelineRasterizationStateCreateInfo rasterizer = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .depthClampEnable = VK_FALSE,
        .lineWidth = metadata->lineWidth == 0 ? 1.0f : metadata->lineWidth,
        .frontFace = VK_FRONT_FACE_CLOCKWISE,
        .polygonMode = metadata->rasterMode - 1,
    };

    switch(metadata->cullMode) {
        case DBC_SHADER_CULL_OFF: rasterizer.cullMode = VK_CULL_MODE_NONE; break;
        case DBC_SHADER_CULL_BACK: rasterizer.cullMode = VK_CULL_MODE_BACK_BIT; break;
        case DBC_SHADER_CULL_FRONT: rasterizer.cullMode = VK_CULL_MODE_FRONT_BIT; break;
        default:
            VK_ERROR(system->vklog, "Unknown cull mode for shader {uint32_t} [{char*}]", shader->handle, shader->assetTag);
            goto end;
    }

    VkPipelineMultisampleStateCreateInfo multisampling = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .sampleShadingEnable = VK_FALSE,
        .rasterizationSamples = 1,
    };

    bool blendCheckks[] = {
        metadata->srcAlpha > DBC_SHADER_BLEND_FACTOR_ONE_MINUS_SRC1_ALPHA,
        metadata->dstAlpha > DBC_SHADER_BLEND_FACTOR_ONE_MINUS_SRC1_ALPHA,
        metadata->srcColor > DBC_SHADER_BLEND_FACTOR_ONE_MINUS_SRC1_ALPHA,
        metadata->dstColor > DBC_SHADER_BLEND_FACTOR_ONE_MINUS_SRC1_ALPHA,
    };

    if (dbc_anyBool(blendCheckks)) {
        VK_ERROR(system->vklog, "Unknown blend factor for shader {uint32_t} [{char*}]", shader->handle, shader->assetTag);
        goto end;
    }

    VkPipelineColorBlendAttachmentState colorBlendAttachment = {
        .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
        .blendEnable = metadata->blendFlags & DBC_SHADER_BLEND_FLAGS_ENABLED ? VK_TRUE : VK_FALSE,
        .srcAlphaBlendFactor = metadata->srcAlpha - 1,
        .dstAlphaBlendFactor = metadata->dstAlpha - 1,
        .srcColorBlendFactor = metadata->srcColor - 1,
        .dstColorBlendFactor = metadata->dstColor - 1,
    };

    if (colorBlendAttachment.blendEnable == VK_TRUE) {
        if ((code = blendFlagsToBlendOp(metadata->blendFlags, &colorBlendAttachment.colorBlendOp))) {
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
        .pStages = pipelineStages,
        .pVertexInputState = &vertexInputInfo,
        .pInputAssemblyState = &inputAssembly,
        .pViewportState = &viewportState,
        .pRasterizationState = &rasterizer,
        .pMultisampleState = &multisampling,
        .pColorBlendState = &colorBlending,
        .pDynamicState = &dynamicState,
        .layout = shader->layout,
        .renderPass = DBC_VK_OPTEXT_DYNAMIC_RENDERING(system) ? VK_NULL_HANDLE : VK_NULL_HANDLE, // TODO: put this in once render passes are implemented
        .pNext = DBC_VK_OPTEXT_DYNAMIC_RENDERING(system) ? &renderingInfo : NULL
    };

    if ((result = vkCreateGraphicsPipelines(system->device, VK_NULL_HANDLE, 1, &pipelineInfo, system->cpuAllocator, &shader->pipeline))) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(system->vklog, "Failed to create shader pipeline: {vkresult} {code}", result, code);
        goto end;
    }

end:
    for(size_t i = 0; i < moduleCount; i++) {
        vkDestroyShaderModule(system->device, modules[i], system->cpuAllocator);
    }

    DBC_SCRATCH_POP();
    return code;
}



ErrorCode dbc_vkShaderCreate(DBCVkSystem* system, const DBCCmdShaderCreate* createData, DBCVkShader* shaderOut) {
    ErrorCode code = ERR_SUCCESS;
    DBC_SCRATCH_PUSH();

    // We have to rebuild the command in order to handle source based shaders
    DBCCmdShaderCreate cmd = {
        .type = createData->type,
        .extension =  createData->extension,
        .data = {
            .metadata = createData->data.metadata,
        }
    };


    for (size_t i = 0; i < DBC_MAX_SHADER_STAGES; i++) {
        const DBCShaderStage* stage = &createData->data.stages[i];

        if (stage->type == DBC_SHADER_STAGE_NONE) { break; }

        switch (stage->language) {
            case DBC_SHADER_LANG_SPV: {
                cmd.data.stages[i] = *stage;
                break;
            }
            case DBC_SHADER_LANG_GLSL: {
                if (!dbc_glslToSPIRVCompilerAvailable()) {
                    VK_ERROR(system->vklog, "Shader requested GLSL stage, but no GLSL compiler available");
                    return ERR_NO_COMPILER;
                }

                GLSLContext glslctx = {
                    .allocator = dbc_scratchAllocator()
                };

                DBCOptSPIRVResult result = dbc_glslCompileToSPIRV(stage->as.text, stage->type, &glslctx);
                if (!result.valid) {
                    VK_ERROR(system->vklog, "Failed to compile shader: {code}", result.code);
                    code = ERR_COMPILATION_FAILED;
                    goto end;
                }

                cmd.data.stages[i] = (DBCShaderStage){
                    .type = stage->type,
                    .language = DBC_SHADER_LANG_SPV,
                    .as.binary = {
                        .data = result.value.spirv,
                        .len = result.value.spirvLen
                    }
                };
            }
            case DBC_SHADER_LANG_HLSL:
            case DBC_SHADER_LANG_SLANG:
                code = ERR_UNSUPPORTED_SHADER_LANG;
                goto end;
            default:
                code = ERR_UNHANDLED_CASE;
                goto end;
        }
    }

    defaultShaderMeta(&cmd.data.metadata);

    memset(shaderOut, 0, sizeof(*shaderOut));
    shaderOut->allocator = system->base.allocator;


    DBCRenderExtension* ext = createData->extension;
    while (ext) {
        if (ext->type == DBC_RENDEXT_ASSET_TAG) {
            DBCRenderExtAssetTag* tag = (DBCRenderExtAssetTag*)ext;
            dbc_strncpy(shaderOut->assetTag, tag->tag, sizeof(shaderOut->assetTag));
        }

        ext = ext->next;
    }

    if ((code = dbc_vkShaderIntrospect(system, shaderOut, &cmd))) {
        VK_ERROR(system->vklog, "Shader [{char*}] introspection failed: {code}", shaderOut->assetTag, code);
        goto end;
    }

    if ((code = dbc_vkShaderMakePipelineLayout(system, shaderOut))) {
        VK_ERROR(system->vklog, "Shader [{char*}] pipeline layout creation failed: {code}", shaderOut->assetTag, code);
        goto end;
    }

    if ((code = dbc_vkShaderMakePipeline(system, shaderOut, &cmd))) {
        VK_ERROR(system->vklog, "Shader [{char*}] pipeline creation failed: {code}", shaderOut->assetTag, code);
        goto end;
    }

end:
    DBC_SCRATCH_POP();

    if (code) {
        if (shaderOut->pipeline) {
            vkDestroyPipeline(system->device, shaderOut->pipeline, system->cpuAllocator);
        }

        if (shaderOut->layout) {
            vkDestroyPipelineLayout(system->device, shaderOut->layout, system->cpuAllocator);
        }

        dbc_vkShaderDestroyIntrospectionData(shaderOut);
        memset(shaderOut, 0, sizeof(*shaderOut));
    }

    return code;
}

static void recurseFreeLocation(DBCAllocator* a, DBCVkShaderLocation* loc) {
    if (!a || !loc) {
       return;
    }

    for(size_t i = 0; i < loc->childCount; i++) {
        recurseFreeLocation(a, &loc->children[i]);
    }

    dbc_free(a, loc->children);
    loc->children = NULL;
    loc->childCount = 0;

    memset(loc->name, 0, DBCVK_SHADER_MAX_STRING);
    memset(loc->varInfo.typeName, 0, DBCVK_SHADER_MAX_STRING);
}

void dbc_vkShaderDestroyIntrospectionData(DBCVkShader* shader) {
    if (!shader) { return; }

    for(size_t i = 0; i < shader->inputCount; i++) {
        recurseFreeLocation(shader->allocator, &shader->inputs[i]);
    }

    for(size_t i = 0; i < shader->pushConstantCount; i++) {
        recurseFreeLocation(shader->allocator, &shader->pushConstants[i]);
    }

    for(size_t i = 0; i < DBCVK_SHADER_MAX_DESCRIPTOR_SETS; i++) {
        recurseFreeLocation(shader->allocator, &shader->descriptorSets[i]);
    }

    if (shader->inputs) {
        dbc_free(shader->allocator, shader->inputs);
        shader->inputs = NULL;
        shader->inputCount = 0;
    }

    if (shader->pushConstants) {
        dbc_free(shader->allocator, shader->pushConstants);
        shader->pushConstants = NULL;
        shader->pushConstantCount = 0;
    }
}



void dbc_vkShaderDestroy(DBCVkSystem* system, DBCVkShader* shader) {
    dbc_vkShaderDestroyIntrospectionData(shader);

    if (shader->pipeline) {
        vkDestroyPipeline(system->device, shader->pipeline, system->cpuAllocator);
        shader->pipeline = VK_NULL_HANDLE;
    }

    if (shader->layout) {
        vkDestroyPipelineLayout(system->device, shader->layout, system->cpuAllocator);
        shader->layout = VK_NULL_HANDLE;
    }

    for(size_t i = 0; i < DBCVK_SHADER_MAX_DESCRIPTOR_SETS; i++) {
        if (shader->descriptorLayouts[i] != VK_NULL_HANDLE) {
            vkDestroyDescriptorSetLayout(system->device, shader->descriptorLayouts[i], system->cpuAllocator);
        }
    }

    memset(shader, 0, sizeof(*shader));
}