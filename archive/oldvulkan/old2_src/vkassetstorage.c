#include "dbc/render/vulkan/vkassetstorage.h"

#include "dbc/render/vulkan/vkmaterial.h"
#include "dbc/render/vulkan/vkrenderer.h"
#include "dbc/render/vulkan/vkshader.h"
#include "dbc/render/vulkan/vkmesh.h"

// The DBC_SSA's semantics around pointers are a little weird,
// note all the double pointer stuff going around when modifying this code

VkShader* __dbc_vkAssetGetShader(VkAssetStorage* self, ResourceHandle handle) {
    VkShader** ptr =  dbc_stableSparseArrayAt(&self->shaders, handle);
    if (ptr) { return *ptr; }
    return NULL;
}

VkMaterial* __dbc_vkAssetsGetMaterial(VkAssetStorage* self, ResourceHandle handle) {
    VkMaterial** ptr = dbc_stableSparseArrayAt(&self->materials, handle);
    if (ptr) { return *ptr; }
    return NULL;
}

VkMesh* __dbc_vkAssetsGetMesh(VkAssetStorage* self, ResourceHandle handle) {
    VkMesh** ptr = dbc_stableSparseArrayAt(&self->meshes, handle);
    if (ptr) { return *ptr; }
    return NULL;
}

ResourceHandle __dbc_vkAssetsInsertShader(VkAssetStorage* self, VkShader* shader) {
    return dbc_stableSparseArrayInsert(&self->shaders, &shader);
}

ResourceHandle __dbc_vkAssetsInsertMaterial(VkAssetStorage* self, VkMaterial* material) {
    return dbc_stableSparseArrayInsert(&self->materials, &material);
}

ResourceHandle __dbc_vkAssetsInsertMesh(VkAssetStorage* self, VkMesh* mesh) {
    return dbc_stableSparseArrayInsert(&self->meshes, &mesh);
}

void __dbc_vkAssetsDeinit(VkAssetStorage* self) {

    /*
    DBCIter beg = self->shaders.iterable.begin(&self->shaders);
    DBCIter end = self->shaders.iterable.end(&self->shaders);

    while(!dbc_iterEqual(&beg, &end)) {
        DBCOptConItem item = dbc_iterDeref(&beg);
        if (!item.valid) { continue; }
        VkShader** s = item.value;
        VkShader* shader = *s;
        shader->deinit(shader, self->parent);
    }
    */

    foreach(VkShader**, shader, &self->shaders) {
        VkShader* shad = *shader;
        shad->deinit(shad, self->parent);
    }

    foreach(VkMaterial**, mat, &self->materials) {
        VkMaterial* m = *mat;
        m->deinit(m, self->parent);
    }

    foreach(VkMesh**, mesh, &self->meshes) {
        VkMesh* m = *mesh;
        m->deinit(m, self->parent);
    }

    dbc_stableSparseArrayDeinit(&self->shaders);
    dbc_stableSparseArrayDeinit(&self->textures);
    dbc_stableSparseArrayDeinit(&self->materials);
    dbc_stableSparseArrayDeinit(&self->meshes);
}

ErrorCode dbc_vkAssetStorageInit(VkRenderer* renderer, VkAssetStorage* storageOut) {
    storageOut->shaders = dbc_stableSparseArrayInit(void*, renderer->alloc);
    storageOut->textures = dbc_stableSparseArrayInit(void*, renderer->alloc);
    storageOut->materials = dbc_stableSparseArrayInit(void*, renderer->alloc);
    storageOut->meshes = dbc_stableSparseArrayInit(void*, renderer->alloc);

    storageOut->getShader = __dbc_vkAssetGetShader;
    storageOut->getMaterial = __dbc_vkAssetsGetMaterial;
    storageOut->getMesh = __dbc_vkAssetsGetMesh;

    storageOut->insertShader = __dbc_vkAssetsInsertShader;
    storageOut->insertMaterial = __dbc_vkAssetsInsertMaterial;
    storageOut->insertMesh = __dbc_vkAssetsInsertMesh;

    storageOut->deinit = __dbc_vkAssetsDeinit;
    storageOut->parent = renderer;

    return ERR_SUCCESS;
}
