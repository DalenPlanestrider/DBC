#ifndef DBC_VKASSETSTORAGE_H
#define DBC_VKASSETSTORAGE_H

#include "dbc/container/stablesparsearray.h"
#include "dbc/render/render.h"
#include "dbc/render/vulkan/volk.h"

struct VkRenderer;
typedef struct VkRenderer VkRenderer;

struct VkShader;
typedef struct VkShader VkShader;

struct VkTexture;
typedef struct VkTexture VkTexture;

struct VkMaterial;
typedef struct VkMaterial VkMaterial;

struct VkMesh;
typedef struct VkMesh VkMesh;

struct VkAssetStorage;
typedef struct VkAssetStorage VkAssetStorage;

struct VkAssetStorage {
    VkRenderer* parent;

    DBCStableSparseArray shaders;
    DBCStableSparseArray textures;
    DBCStableSparseArray materials;
    DBCStableSparseArray meshes;

    VkShader* (*getShader)(VkAssetStorage* self, ResourceHandle handle);
    VkTexture* (*getTexture)(VkAssetStorage* self, ResourceHandle handle);
    VkMaterial* (*getMaterial)(VkAssetStorage* self, ResourceHandle handle);
    VkMesh* (*getMesh)(VkAssetStorage* self, ResourceHandle handle);

    ResourceHandle (*insertShader)(VkAssetStorage* self, VkShader* shader);
    ResourceHandle (*insertTexture)(VkAssetStorage* self, VkTexture* texture);
    ResourceHandle (*insertMaterial)(VkAssetStorage* self, VkMaterial* material);
    ResourceHandle (*insertMesh)(VkAssetStorage* self, VkMesh* mesh);

    void (*deinit)(VkAssetStorage* self);
};

ErrorCode dbc_vkAssetStorageInit(VkRenderer* renderer, VkAssetStorage* storageOut);



#endif //DBC_VKASSETSTORAGE_H
