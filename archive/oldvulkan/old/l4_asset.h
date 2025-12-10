#ifndef DBC_VULKAN_ASSET_H
#define DBC_VULKAN_ASSET_H

#include "dbc/render/vulkan/l1_base.h"
#include "dbc/render/vulkan/l2_window.h"
#include "dbc/render/vulkan/l3_alloc.h"
#include "dbc/render/render.h"

#include "dbc/container.h"

#define DBC_VK_MAX_SHADER_STAGES 8

typedef struct VkTexture {
    int garbage;
} VkTexture;





/** A shader input describes a particular input (vertex attribute)
 * of the shader, including its name, the data type, the location,
 * the offset, and the vulkan type
 */
typedef struct VkShaderInput {
    str* name;
    DBCVertexField type;
    uint32_t location;
    uint32_t offset;
    VkFormat format;
} VkShaderInput;

/** A shader uniform holds only its name, size, and
 * local offset in the binding.
 */
typedef struct VkShaderUniform {
    str* name;
    VkDeviceSize offset;
    VkDeviceSize size;
} VkShaderUniform;

/** A shader binding holds the variable name, as well
 * as the total size and offset of the structure in the
 * buffer. It contains a list of individual uniforms in the binding.
 */
typedef struct VkShaderBinding {
    str* name;
    VkDeviceSize offset;
    VkDeviceSize size;
    uint32_t binding;

    VkShaderUniform* uniforms;
    size_t uniformCount;
} VkShaderBinding;


/** A Shader Stage Info holds information about a particular stage of a shader.
 * This includes what type it is, and all the bindings (uniform blocks) that
 * the shader consumes.
 */
typedef struct VkShaderStageInfo {
    DBCShaderStageType stageType;
    VkShaderBinding* bindings;
    size_t bindingCount;
} VkShaderStageInfo;


typedef struct VkShaderPushConstantBlock {
    int garbage;
} VkShaderPushConstantBlock;

typedef struct VkShader {
    DBCAllocator* allocator;

    // General purpose data 
    VkPipelineLayout layout;
    VkPipeline pipeline;
    VkDescriptorSetLayout descriptorSetLayout;

    // Things related to vertex input
    VkShaderInput* inputs;
    size_t inputCount;
    uint32_t vertexStride;      // How big (in bytes) a vertex is

    // Things related to push constants
    VkShaderPushConstantBlock pushBlock;

    // Stage data
    VkShaderStageInfo* stages;
    size_t stageCount;

    // Other accounting info
    size_t totalUBOSize;            // How big a UBO for this shader has to be
    uint32_t totalBindingCount;     // The total number of bindings this shader has
} VkShader;

typedef struct VkOptShader {
    bool valid;
    ErrorCode code;
    VkShader shader;
} VkOptShader;



















typedef struct VkUniformBuffer {
    VkAllocatedBuffer allocatedBuf;
    uint32_t generation;
} VkUniformBuffer;

struct VkBufferMapping;
typedef struct VkBufferMapping VkBufferMapping;
struct VkBufferMapping {
    VkBufferMapping* children;
    size_t childCount;
    size_t offset;
    size_t size;
    str* name;
};

typedef struct VkMaterial {
    ssize_t shader;
    ssize_t textures[DBC_MAX_MATERIAL_TEXTURES];

    VkDescriptorPool descriptorPool;
    VkDescriptorSet* descriptorSets;

    void* primaryUBOData;
    uint32_t primaryGeneration;
    size_t primarySize;

    VkBufferMapping* bufferMaps;
    size_t bufferMapCount;

    VkUniformBuffer* frameUBOs;
} VkMaterial;

typedef struct VkMesh {
    VkAllocatedBuffer vertbuf;
    VkAllocatedBuffer indbuf;
    size_t vertCount;
    size_t indCount;
} VkMesh;

typedef struct VkAssets {
    DBCAllocator* allocator;
    
    DBCStableSparseArray shaders;
    DBCStableSparseArray textures;
    DBCStableSparseArray materials;
    DBCStableSparseArray meshes;
} VkAssets;

typedef struct VkOptAssets {
    bool valid;
    ErrorCode code;
    VkAssets* assets;
} VkOptAssets;

typedef struct VkOptMaterial {
    bool valid;
    ErrorCode code;
    VkMaterial material;
} VkOptMaterial;

VkOptAssets dbc_vkAssetsInit(DBCAllocator* allocator);
void dbc_vkAssetsDeinit(DBCVulkanRenderer* vk, VkAssets* assets);

VkShader* dbc_vkGetShader(VkAssets* assets, ssize_t id);
VkTexture* dbc_vkGetTexture(VkAssets* assets, ssize_t id);
VkMaterial* dbc_vkGetMaterial(VkAssets* assets, ssize_t id);
VkMesh* dbc_vkGetMesh(VkAssets* assets, ssize_t id);

ssize_t dbc_vkAddShader(VkAssets* assets, VkShader* shader);
ssize_t dbc_vkAddTexture(VkAssets* assets, VkTexture* texture);
ssize_t dbc_vkAddMaterial(VkAssets* assets, VkMaterial* material);
ssize_t dbc_vkAddMesh(VkAssets* assets, VkMesh* mesh);


VkOptShader dbc_vkShaderInit(DBCVulkanRenderer* vk, DBCShaderStage* stages, size_t stageCount);
void dbc_vkShaderDeinit(DBCVulkanRenderer* vk, VkShader* shader);

VkOptMaterial dbc_vkMaterialInit(DBCVulkanRenderer* vk, VkWindowScope* scope, ssize_t shader, ssize_t* nullable textures);
void dbc_vkMaterialDeinit(DBCVulkanRenderer* vk, VkWindowScope* scope, VkMaterial* material);


#endif //DBC_VULKAN_ASSET_H