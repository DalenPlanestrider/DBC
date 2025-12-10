#ifndef DBC_VKCORE_H
#define DBC_VKCORE_H

#include "dbc/render/render.h"
#include "dbc/render/vulkan/volk.h"
#include "dbc/render/vulkan/spirv_reflect.h"

// The maximum number of textures that a material can hold
#define DBCVK_MATERIAL_MAX_TEXTURES DBC_MAX_MATERIAL_TEXTURES

// The freambuffer attachment configuration
#define DBCVK_ATTACHMENT_COUNT 2
#define DBCVK_ATTACHMENT_COLOR_INDEX 0
#define DBCVK_ATTACHMENT_DEPTH_STENCIL_INDEX 1

// How many descriptors a pool can allocate before a new pool needs to be allocated
#define DBCVK_DESCRIPTOR_POOL_CAPACITY 64

// The maximum number of sets a shader can use
#define DBCVK_SHADER_MAX_DESCRIPTOR_SETS 4

// The indices of various bind points of the shader
#define DBCVK_SHADER_GLOBAL_SET_INDEX 0
#define DBCVK_SHADER_PASS_SET_INDEX 1
#define DBCVK_SHADER_MATERIAL_SET_INDEX 2
#define DBCVK_SHADER_OBJECT_SET_INDEX 3

#define DBCVK_MAX_ASSET_TAG_LENGTH 64

// A single framebuffer with all its attachments
struct DBCVkFramebuffer;
typedef struct DBCVkFramebuffer DBCVkFramebuffer;

// A logical framebuffer, a render source
struct DBCVkRenderSource;
typedef struct DBCVkRenderSource DBCVkRenderSource;

// The vulkan renderer
struct DBCVkSystem;
typedef struct DBCVkSystem DBCVkSystem;

// A GPU-side allocator, see vkallocator
struct DBCVkAllocator;
typedef struct DBCVkAllocator DBCVkAllocator;

// A location in a shader, a set, a binding, or a member
struct DBCVkShaderLocation;
typedef struct DBCVkShaderLocation DBCVkShaderLocation;

// A collection of info about a physical device
struct DBCVkPhysicalDeviceInfo;
typedef struct DBCVkPhysicalDeviceInfo DBCVkPhysicalDeviceInfo;

// A refcounted descriptor pool for allocating descriptor sets from
struct DBCVkDescriptorPool;
typedef struct DBCVkDescriptorPool DBCVkDescriptorPool;

// A render target, a place to present frames
struct DBCVkRenderTarget;
typedef struct DBCVkRenderTarget DBCVkRenderTarget;

struct DBCVkShader;
typedef struct DBCVkShader DBCVkShader;

struct DBCVkTexture;
typedef struct DBCVkTexture DBCVkTexture;

struct DBCVkMaterial;
typedef struct DBCVkMaterial DBCVkMaterial;

struct DBCVkMesh;
typedef struct DBCVkMesh DBCVkMesh;

struct DBCVkFont;
typedef struct DBCVkFont DBCVkFont;

struct DBCVkText;
typedef struct DBCVkText DBCVkText;

struct DBCVkResource;
typedef struct DBCVkResource DBCVkResource;

struct DBCVkResource {
    DBCResourceHandle handle;
};





typedef enum DBCVkMemoryLocation {
    DBCVK_MEMORY_LOCATION_DEVICE,
    DBCVK_MEMORY_LOCATION_HOST
} DBCVkMemoryLocation;

typedef struct DBCVkAllocationInfo {
    VkMemoryPropertyFlags requiredFlags;
    DBCVkMemoryLocation memoryLocation;
    VkBufferUsageFlags bufferUsage;
    VkDeviceSize bufferSize;
    VkImageUsageFlags imageUsage;
    VkExtent3D imageDimensions;
    size_t imageChannels;
} DBCVkAllocationInfo;

typedef struct DBCVkAllocation {
    // Binary layout matches VmaAllocationInfo up to 'size' field,
    // with additional 32 bytes to store the VmaAllocation opaquely
    uint32_t memoryType;
    VkDeviceMemory deviceMemory;
    VkDeviceSize offset;
    VkDeviceSize size;
    uint8_t padding[sizeof(void*) * 4];
} DBCVkAllocation;

typedef struct DBCVkImage {
    VkImage image;
    DBCVkAllocation allocation;
} DBCVkImage;

typedef struct DBCVkBuffer {
   VkBuffer buffer;
   DBCVkAllocation allocation;
} DBCVkBuffer;

typedef struct DBCVkBufferTransfer {
    DBCVkBuffer* source;
    DBCVkBuffer* dst;
    size_t srcOffset, dstOffset;
    size_t size;
} DBCVkBufferTransfer;

typedef struct DBCVkImageTransfer {
    DBCVkBuffer* source;
    DBCVkImage* dst;
    size_t srcOffset;
    VkOffset3D dstOffset;
    VkExtent3D dstExtent;
} DBCVkImageTransfer;

typedef struct DBCVkDescriptorSetArray {
    DBCAllocator* allocator;
    uint32_t poolID;
    VkDescriptorSet* sets;
    size_t setCount;
} DBCVkDescriptorSetArray;

ErrorCode dbc_vkErrToDBCErr(VkResult result);
ErrorCode dbc_spvErrToDBCErr(SpvReflectResult result);
void dbc_vkErrPrint(DBCPrintBuffer* buffer, va_list* args, const char* mod);
void dbc_spvErrPrint(DBCPrintBuffer* buffer, va_list* args, const char* mod);

ErrorCode dbc_vkBufferTransfer(DBCVkSystem* system, const DBCVkBufferTransfer* transfer);

ErrorCode dbc_vkImageTransitionInline(VkCommandBuffer buffer, DBCVkImage* image, VkImageLayout from, VkImageLayout to);
ErrorCode dbc_vkImageTransition(DBCVkSystem* system, DBCVkImage* image, VkImageLayout from, VkImageLayout to);

void dbc_vkImageTransferInline(VkCommandBuffer buffer, const DBCVkImageTransfer* transfer);
ErrorCode dbc_vkImageTransfer(DBCVkSystem* system, const DBCVkImageTransfer* transfer);

ErrorCode dbc_vkResizeTransferBuffer(DBCVkSystem* system, size_t bytes);

#define VK_VERBOSE(log, ...) dbc_logWrite(log, DBC_LOGLEVEL_VERBOSE, __VA_ARGS__)
#define VK_TRACE(log, ...) dbc_logWrite(log, DBC_LOGLEVEL_TRACE, __VA_ARGS__)
#define VK_INFO(log, ...) dbc_logWrite(log, DBC_LOGLEVEL_INFO, __VA_ARGS__)
#define VK_WARN(log, ...) dbc_logWrite(log, DBC_LOGLEVEL_WARN, __VA_ARGS__)
#define VK_ERROR(log, ...) dbc_logWrite(log, DBC_LOGLEVEL_ERROR, __VA_ARGS__)


#endif //DBC_VKCORE_H
