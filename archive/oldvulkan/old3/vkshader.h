#ifndef DBC_VKSHADER_H
#define DBC_VKSHADER_H

#include "dbc/render/vulkan/vkcore.h"

#define DBCVK_SHADER_MAX_STRING 64

typedef enum VkShaderLocationType {
    DBCVK_SHADER_LOCATION_NONE,
    DBCVK_SHADER_LOCATION_INPUT,
    DBCVK_SHADER_LOCATION_SET,
    DBCVK_SHADER_LOCATION_BINDING,
    DBCVK_SHADER_LOCATION_MEMBER,
    DBCVK_SHADER_LOCATION_PUSH,
} VkShaderLocationType;

typedef enum DBCVkShaderVarTypeFlags {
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
} DBCVkShaderVarTypeFlags;

typedef enum DBCVkShaderPushInterfaceFlags {
    DBCVK_SHADER_PUSH_INTERFACE_NONE                = 0x0000000000000000,
    DBCVK_SHADER_PUSH_INTERFACE_TRANSFORM           = 0x0000000000000001, // mat4  - the composite mvp transform
    DBCVK_SHADER_PUSH_INTERFACE_MESH                = 0x0000000000000002, // mat4  - the mesh -> worldspace transform
    DBCVK_SHADER_PUSH_INTERFACE_COLOR               = 0x0000000000000004, // vec4  - a mesh or object wide color
    DBCVK_SHADER_PUSH_INTERFACE_EXTENT_SCREEN       = 0x0000000000000008, // vec4  - an extent of the screen
    DBCVK_SHADER_PUSH_INTERFACE_EXTENT_TEX          = 0x0000000000000010, // vec4  - an extent in a texture
    DBCVK_SHADER_PUSH_INTERFACE_FLAGS_TEX           = 0x0000000000000020, // uvec4 - the texture bound flags
    DBCVK_SHADER_PUSH_INTERFACE_INSTANCE_COUNT      = 0x0000000000000040, // uint  - the number of instances in the ssbo
    DBCVK_SHADER_PUSH_INTERFACE_TEX_SLICE_PARAM     = 0x0000000000000080, // uint  - the number of instances in the ssbo
    DBCVK_SHADER_PUSH_INTERFACE_COORD_SLICE_PARAM   = 0x0000000000000100, // uint  - the number of instances in the ssbo
    DBCVK_SHADER_PUSH_INTERFACE_MAX             = 0xFFFFFFFFFFFFFFFF,
} DBCVkShaderPushInterfaceFlags;
#define DBCVK_SHADER_PUSH_FLAG_COUNT 9

const char* dbc_vkShaderPushInterfaceFlagName(DBCVkShaderPushInterfaceFlags flags);

typedef enum DBCVkShaderInterfaceFlags {
    DBCVK_SHADER_INTERFACE_NONE                     = 0x0000000000000000,
    DBCVK_SHADER_INTERFACE_GLOBAL                   = 0x0000000000000001,
    DBCVK_SHADER_INTERFACE_PASS                     = 0x0000000000000002,
    DBCVK_SHADER_INTERFACE_MATERIAL_UBO             = 0x0000000000000004,
    DBCVK_SHADER_INTERFACE_MATERIAL_TEX0            = 0x0000000000000008,
    DBCVK_SHADER_INTERFACE_MATERIAL_TEXTURES        = 0x0000000000000010,
    DBCVK_SHADER_INTERFACE_MATERIAL_PUSH_CONSTANTS  = 0x0000000000000020,
    DBCVK_SHADER_INTERFACE_MAX                      = 0xFFFFFFFFFFFFFFFF,
} DBCVkShaderInterfaceFlags;


typedef struct DBCVkShaderVarInfo {
    DBCVkShaderVarTypeFlags typeFlags;
    uint32_t arrayLength;
    char typeName[DBCVK_SHADER_MAX_STRING];

    struct { bool signedness; uint32_t width; } numeric;
    struct { uint32_t components; } vector;
    struct { uint32_t columns; uint32_t rows; } matrix;
} DBCVkShaderVarInfo;

struct DBCVkShaderLocation {
    char name[DBCVK_SHADER_MAX_STRING];
    size_t size;
    size_t offset;
    VkShaderLocationType type;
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
        //struct {} push;
        //struct {} member;
    } as;

    DBCVkShaderLocation* children;
    size_t childCount;
};

typedef enum DBCVkShaderRequirements {
    DBCVK_SHADER_REQUIREMENTS_NONE = 0,
    DBCVK_SHADER_REQUIREMENTS_MESH = 0x01,
    DBCVK_SHADER_REQUIREMENTS_GLOBAL = 0x02,
    DBCVK_SHADER_REQUIREMENTS_PASS = 0x04,
    DBCVK_SHADER_REQUIREMENTS_MATERIAL = 0x08,
    DBCVK_SHADER_REQUIREMENTS_OBJECT = 0x10,
    DBCVK_SHADER_REQUIREMENTS_PUSH = 0x20,
    DBCVK_SHADER_REQUIREMENTS_TEXTURE = 0x40,
} DBCVkShaderRequirements;

typedef struct DBCVkShader {
    DBCResourceHandle handle;

    char assetTag[DBCVK_MAX_ASSET_TAG_LENGTH];
    DBCVkShaderRequirements requirements;
    DBCVkShaderInterfaceFlags interface;

    DBCAllocator* allocator;

    VkPipelineLayout layout;
    VkPipeline pipeline;

    DBCVkShaderLocation* inputs;
    size_t inputCount;

    DBCVkShaderLocation* pushConstants;
    size_t pushConstantCount;
    DBCVkShaderPushInterfaceFlags pushInterface;
    size_t pushBlockSize;

    DBCVkShaderLocation descriptorSets[DBCVK_SHADER_MAX_DESCRIPTOR_SETS];
    VkDescriptorSetLayout descriptorLayouts[DBCVK_SHADER_MAX_DESCRIPTOR_SETS];
    size_t descriptorSetCount;
    size_t descriptorLayoutCount;

    size_t vertexStride;
} DBCVkShader;


/** Create a shader from SPIR-V data.
 *
 * @param system The render system
 * @param createData The data needed to create the data. See the struct definition for details.
 * @param shaderOut The returned shader
 * @return
 */
ErrorCode dbc_vkShaderCreate(DBCVkSystem* system, const DBCCmdShaderCreate* createData, DBCVkShader* shaderOut);

/** Destroy a created shader. Safe to call on NULL or zero init shaders
 * @param system The render system
 * @param shader The shader to destroy
 */
void dbc_vkShaderDestroy(DBCVkSystem* system, DBCVkShader* shader);


#endif //DBC_VKSHADER_H
