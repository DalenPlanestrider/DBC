#ifndef DBC_VKSHADER_H
#define DBC_VKSHADER_H


#include "dbc/render/vulkan/vkcore.h"
#include "dbc/render/render.h"

enum DBCVkShaderVarTypeFlags {
    DBCVK_SHADER_VAR_FLAG_NONE      = 0x00,
    DBCVK_SHADER_VAR_FLAG_FLOAT     = 0x01,
    DBCVK_SHADER_VAR_FLAG_INT       = 0x02,
    DBCVK_SHADER_VAR_FLAG_BOOL      = 0x04,
    DBCVK_SHADER_VAR_FLAG_VECTOR    = 0x08,
    DBCVK_SHADER_VAR_FLAG_MATRIX    = 0x10,
    DBCVK_SHADER_VAR_FLAG_ARRAY     = 0x20,
    DBCVK_SHADER_VAR_FLAG_STRUCT    = 0x40,
    DBCVK_SHADER_VAR_FLAG_SAMPLER   = 0x80,
    DBCVK_SHADER_VAR_FLAG_IMAGE     = 0x100,
};

enum DBCVkShaderLocationType {
    DBCVK_SHADER_LOCATION_NONE,
    DBCVK_SHADER_LOCATION_INPUT,
    DBCVK_SHADER_LOCATION_SET,
    DBCVK_SHADER_LOCATION_BINDING,
    DBCVK_SHADER_LOCATION_MEMBER,
    DBCVK_SHADER_LOCATION_PUSH,
};

struct DBCVkShaderVarInfo {
    DBCVkShaderVarTypeFlags typeFlags;
    uint32_t arrayLength;
    char typeName[DBCVK_SHADER_MAX_STRING];

    struct { bool signedness; uint32_t width; } numeric;
    struct { uint32_t components; } vector;
    struct { uint32_t columns; uint32_t rows; } matrix;
};

struct DBCVkShaderLocation {
    char name[DBCVK_SHADER_MAX_STRING];
    size_t size;
    size_t offset;
    DBCVkShaderLocationType type;
    VkShaderStageFlagBits stages;
    DBCVkShaderVarInfo varInfo;

    union {
        struct {
            uint32_t location;
            VkFormat format;
        } input;
        struct { uint32_t id; } set;
        struct {
            uint32_t id, descriptorCount;
            VkDescriptorType type;
        } binding;
    } as;

    DBCVkShaderLocation* children;
    size_t childCount;
};

struct DBCVkShader {
    DBCResource handle;
    uint32_t refct;

    char tag[DBCVK_SHADER_MAX_ASSET_TAG];
    DBCShaderMetadata meta;

    VkPipelineLayout layout;
    VkPipeline pipeline;

    DBCVkShaderLocation* inputs;
    size_t inputCount;
    size_t vertexStride;

    DBCVkShaderLocation sets[DBCVK_SHADER_MAX_DESCRIPTOR_SETS];
    VkDescriptorSetLayout descriptorLayouts[DBCVK_SHADER_MAX_DESCRIPTOR_SETS];

    DBCVkShaderLocation* pushConstants;
    size_t pushConstantCount;
    size_t pushBlockSize;
};

ErrorCode dbc_vkShaderInit(DBCVkSystem* system, const DBCCmdShaderCreate* data, DBCVkShader* shader);
void dbc_vkShaderDeinit(DBCVkSystem* system, DBCVkShader* shader);


#endif //DBC_VKSHADER_H
