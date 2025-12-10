#ifndef DBC_SPIRV_H
#define DBC_SPIRV_H

#include "dbc/core/core.h"

#if DBC_VULKAN_PRESENT
#include <vulkan/vulkan_core.h>
#else
typedef uint32_t VkFormat;
typedef uint32_t VkDescriptorType;
#endif

typedef enum {
    DBC_SPV_DATA_NONE,
    DBC_SPV_DATA_INPUT,
    DBC_SPV_DATA_SET,
    DBC_SPV_DATA_BINDING,
    DBC_SPV_DATA_MEMBER,
    DBC_SPV_DATA_PUSH,
} DBCSPVLocationType;

typedef enum {
    DBC_SPV_VAR_FLAG_NONE      = 0x00,
    DBC_SPV_VAR_FLAG_FLOAT     = 0x01,
    DBC_SPV_VAR_FLAG_INT       = 0x02,
    DBC_SPV_VAR_FLAG_BOOL      = 0x04,
    DBC_SPV_VAR_FLAG_VECTOR    = 0x08,
    DBC_SPV_VAR_FLAG_MATRIX    = 0x10,
    DBC_SPV_VAR_FLAG_ARRAY     = 0x20,
    DBC_SPV_VAR_FLAG_STRUCT    = 0x40,
    DBC_SPV_VAR_FLAG_SAMPLER   = 0x80,
    DBC_SPV_VAR_FLAG_IMAGE     = 0x100,
} DBCSPVTypeFlags;

typedef struct {
    DBCSPVTypeFlags typeFlags;
    uint32_t arrayLength;
    struct { bool signedness; uint32_t width; } numeric;
    struct { uint32_t components; } vector;
    struct { uint32_t columns; uint32_t rows; } matrix;
} DBCSPVDataTypeInfo;

struct DBCSPVDataLocation;
typedef struct DBCSPVDataLocation DBCSPVDataLocation;

struct DBCSPVDataLocation {
    char name[64];
    size_t size;
    size_t offset;
    DBCSPVLocationType locationType;
    DBCSPVDataLocation* children;
    size_t childCount;

    union {
        struct { uint32_t location; VkFormat format; } input;
        struct { uint32_t id; } set;
        struct { uint32_t id; uint32_t descriptorCount; VkDescriptorType type; };
    };
};

void dbc_printSPIRVInstructions(uint32_t* code, size_t len);

ErrorCode dbc_spirvEnumerateInputs(uint32_t* code, size_t len, DBCSPVDataLocation* locationsOut, size_t maxLocations);

#endif //DBC_SPIRV_H
