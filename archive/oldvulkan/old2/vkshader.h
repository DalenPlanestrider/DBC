#ifndef DBC_VKSHADER_H
#define DBC_VKSHADER_H

#include "dbc/render/vulkan/volk.h"
#include "dbc/core/allocator.h"
#include "dbc/core/string.h"

#include "dbc/render/render.h"

struct VkRenderer;
typedef struct VkRenderer VkRenderer;

struct VkShader;
typedef struct VkShader VkShader;

struct VkShaderLocation;
typedef struct VkShaderLocation VkShaderLocation;

typedef enum {
    VK_SHADER_LOCATION_NONE,
    VK_SHADER_LOCATION_INPUT,
    VK_SHADER_LOCATION_SET,
    VK_SHADER_LOCATION_BINDING,
    VK_SHADER_LOCATION_MEMBER,
    VK_SHADER_LOCATION_PUSH,
} VkShaderLocationType;


struct VkShaderLocation {
    str* name;
    size_t size;
    size_t offset;
    VkShaderLocationType type;

    union {
        struct {
            uint32_t location;
            VkFormat format;
        } input;
        struct { uint32_t id; } set;
        struct {
            uint32_t id;
            VkDescriptorType type;
        } binding;
        //struct {} push;
        //struct {} member;
    } as;

    VkShaderLocation* children;
    size_t childCount;
};

#define VK_SHADER_MAX_DESCRIPTORS 4
#define VK_SHADER_GLOBAL_SET_INDEX 0
#define VK_SHADER_PASS_SET_INDEX 1
#define VK_SHADER_MATERIAL_SET_INDEX 2
#define VK_SHADER_OBJECT_SET_INDEX 3

struct VkShader {
    DBCAllocator* alloc;

    VkPipelineLayout layout;
    VkPipeline pipeline;

    VkShaderLocation* inputs;
    VkShaderLocation* pushConstants;
    size_t inputCount;
    size_t pushConstantCount;

    VkShaderLocation descriptorSets[VK_SHADER_MAX_DESCRIPTORS];
    VkDescriptorSetLayout descriptorLayouts[VK_SHADER_MAX_DESCRIPTORS];
    size_t descriptorSetCount;
    size_t descriptorLayoutCount;

    size_t vertexStride;

    void (*deinit)(VkShader* self, VkRenderer* renderer);
};

ErrorCode dbc_vkShaderInit(VkRenderer* renderer, DBCShaderStage* stages, size_t stageCount, VkShader** shaderOut);

#endif //DBC_VKSHADER_H
