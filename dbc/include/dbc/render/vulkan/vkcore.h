#ifndef DBC_VKCORE_H
#define DBC_VKCORE_H

#include "dbc/render/vulkan/volk.h"
#include "dbc/render/resource.h"

#define DBCVK_MAX_ATTACHMENTS 2
#define DBCVK_SHADER_MAX_STRING 64
#define DBCVK_SHADER_MAX_ASSET_TAG 64
#define DBCVK_SHADER_MAX_DESCRIPTOR_SETS 4

struct DBCVkSystem;
typedef struct DBCVkSystem DBCVkSystem;

struct DBCVkAllocator;
typedef struct DBCVkAllocator DBCVkAllocator;

struct DBCVkResourceManger;
typedef struct DBCVkResourceManager DBCVkResourceManager;

struct DBCVkExtensionManager;
typedef struct DBCVkExtensionManager DBCVkExtensionManager;

struct DBCVkState;
typedef struct DBCVkState DBCVkState;




struct DBCVkResource {
    DBCResource handle;
    uint32_t refct;
};
typedef struct DBCVkResource DBCVkResource;

struct DBCVkPhysicalDeviceInfo;
typedef struct DBCVkPhysicalDeviceInfo DBCVkPhysicalDeviceInfo;

struct DBCVkRenderTarget;
typedef struct DBCVkRenderTarget DBCVkRenderTarget;

struct DBCVkRenderSource;
typedef struct DBCVkRenderSource DBCVkRenderSource;

struct DBCVkImage;
typedef struct DBCVkImage DBCVkImage;

struct DBCVkImageView;
typedef struct DBCVkImageView DBCVkImageView;

struct DBCVkBuffer;
typedef struct DBCVkBuffer DBCVkBuffer;

enum DBCVkMemoryLocation;
typedef enum DBCVkMemoryLocation DBCVkMemoryLocation;

struct DBCVkAllocatorVtable;
typedef struct DBCVkAllocatorVtable DBCVkAllocatorVtable;


enum DBCVkShaderLocationType;
typedef enum DBCVkShaderLocationType DBCVkShaderLocationType;

enum DBCVkShaderVarTypeFlags;
typedef enum DBCVkShaderVarTypeFlags DBCVkShaderVarTypeFlags;

struct DBCVkShaderVarInfo;
typedef struct DBCVkShaderVarInfo DBCVkShaderVarInfo;

struct DBCVkShaderLocation;
typedef struct DBCVkShaderLocation DBCVkShaderLocation;

struct DBCVkShader;
typedef struct DBCVkShader DBCVkShader;

#endif //DBC_VKCORE_H
