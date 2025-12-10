#ifndef DBC_VKMATERIAL_H
#define DBC_VKMATERIAL_H

#include "dbc/render/vulkan/vkcore.h"
#include "dbc/container/uintmap.h"

typedef struct DBCVkMaterial {
    DBCResourceHandle handle;
    char assetTag[DBCVK_MAX_ASSET_TAG_LENGTH];

    DBCResourceHandle textures[DBCVK_MATERIAL_MAX_TEXTURES];
    size_t textureCount;

    uint32_t poolID;

    DBCResourceHandle shader;

    DBCVkBuffer primaryBuffer;
    DBCUintMap offsets;

    void* materialUBOBuffer;
    size_t materialUBOSize;
    uint32_t materialUBOGeneration;
} DBCVkMaterial;

typedef struct DBCVkUBOBinding {
    size_t offset;
    DBCVkDescriptorSetArray* descriptorSet;
    uint32_t generation;
} DBCVkUBOBinding;

typedef struct DBCVkMaterialData {
    DBCResourceHandle textures[DBCVK_MATERIAL_MAX_TEXTURES];
    size_t textureCount;
    DBCResourceHandle shader;
    strview tag;
} DBCVkMaterialData;

ErrorCode dbc_vkMaterialCreate(DBCVkSystem* system, const DBCVkMaterialData* data, DBCVkMaterial* materialOut);
void dbc_vkMaterialDestroy(DBCVkSystem* system, DBCVkMaterial* material);

#define DBCVK_MATERIAL_FRAME_COMPOSITE_KEY(source, frame) ((((uint64_t)source) << 32) | ((uint64_t)frame))


#endif //DBC_VKMATERIAL_H
