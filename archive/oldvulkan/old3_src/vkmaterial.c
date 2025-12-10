#include "dbc/render/vulkan/vkmaterial.h"
#include "dbc/render/vulkan/vksystem.h"
#include "dbc/render/vulkan/vkshader.h"
#include "dbc/render/vulkan/vktexture.h"
#include "dbc/render/vulkan/vksource.h"


ErrorCode dbc_vkMaterialCreate(DBCVkSystem* system, const DBCVkMaterialData* data, DBCVkMaterial* materialOut) {
    ErrorCode code = ERR_SUCCESS;
    memset(materialOut, 0, sizeof(*materialOut));

    DBCVkShader* shader = dbc_vkResourceGet(system, data->shader);
    if (!shader) {
        code = ERR_NO_SHADER;
        goto end;
    }

    for (size_t i = 0; i < DBC_MAX_MATERIAL_TEXTURES; i++) {
        if (data->textures[i] != DBC_INVALID_RESOURCE) {
            DBCVkTexture* texture = dbc_vkResourceGet(system, data->textures[i]);

            if (!texture) {
                code = ERR_NO_TEXTURE;
                goto end;
            }

            materialOut->textures[i] = texture->handle;
        }
        else {
            materialOut->textures[i] = DBC_INVALID_RESOURCE;
        }
    }

    // Get the base stuff we need copied in
    *materialOut = (DBCVkMaterial){
        .textureCount = data->textureCount,
        .shader = data->shader,
        .offsets = dbc_uintMapInit(system->base.allocator, DBCVkUBOBinding),
        .textureCount = data->textureCount,
    };

    if (!dbc_strviewEmpty(data->tag)) {
        dbc_strncpy(materialOut->assetTag, data->tag, sizeof(materialOut->assetTag));
    }

    // Do initial checks to find requested resources

    // Check if the material needs a UBO at all
    DBCVkShaderLocation* materialSet = &shader->descriptorSets[DBCVK_SHADER_MATERIAL_SET_INDEX];

    bool flagsToSkipUBO[] = {
        materialSet->type == DBCVK_SHADER_LOCATION_NONE,
        materialSet->size == 0,
        materialSet->childCount == 0,
        materialSet->childCount > 0 ? materialSet->children[0].as.binding.id != 0 : true
    };

    if (dbc_anyBool(flagsToSkipUBO)) {
        goto end; // Skip creating a UBO if one isn't needed
    }


    // The base size of one of the UBO storages, after accounting for GPU alignment requirements
    size_t baseUBOSize = dbc_alignForward(
        shader->descriptorSets[DBCVK_SHADER_MATERIAL_SET_INDEX].size,
        system->physicalDeviceInfo.properties.limits.minUniformBufferOffsetAlignment
    );

    // And the size of the total array, one for each frame in flight
    size_t totalFrames = 0;
    for(size_t i = 0; i < system->renderSourceCount; i++) {
        totalFrames += system->renderSources[i].maxFrames;
    }

    size_t totalUBOSize;
    try(dbc_safeMulus(&totalUBOSize, baseUBOSize, totalFrames)) {
        goto end;
    }

    if (totalUBOSize >= GIGABYTES(1)) {
        VK_WARN(system->vklog, "Very large material UBO, double check it makes sense: {bytes}", totalUBOSize);
    }

    // Allocate the CPU-side UBO
    if (!((materialOut->materialUBOBuffer = dbc_alloc(system->base.allocator, baseUBOSize)))) {
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    memset(materialOut->materialUBOBuffer, 0, baseUBOSize);
    materialOut->materialUBOSize = baseUBOSize;


    // Allocate the GPU-side UBO
    DBCVkAllocationInfo allocationInfo = {
        .bufferSize = totalUBOSize,
        .bufferUsage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
    };

    try(dbc_vkAllocBuffer(system->gpuAllocator, &allocationInfo, &materialOut->primaryBuffer)) {
        goto end;
    }


    // For each source/frame, create a unique key for that pairing,
    // then create a descriptor set that maps to that area of the GPU-side array
    size_t offset = 0;
    for(size_t i = 0; i < system->renderSourceCount; i++) {
        DBCVkRenderSource* src = &system->renderSources[i];

        for(size_t j = 0; j < src->maxFrames; j++) {
            uint64_t compositeKey = DBCVK_MATERIAL_FRAME_COMPOSITE_KEY(src->id, j);

            DBCVkUBOBinding uboBinding = {
                .offset = offset
            };

            VkDescriptorSetAllocateInfo allocateInfo = {
                .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
                .descriptorSetCount = 1,
                .pSetLayouts = &shader->descriptorLayouts[DBCVK_SHADER_MATERIAL_SET_INDEX],
            };

            DBCVkDescriptorSetArray* descriptorSets = dbc_vkAllocateDescriptors(system, &allocateInfo);
            if (!descriptorSets) {
                VK_ERROR(system->vklog, "Failed to allocate descriptor sets for source/material buffer");
                code = ERR_CASCADING;
                goto end;
            }

            uboBinding.descriptorSet = descriptorSets;

            VkDescriptorBufferInfo bufferInfo = {
                .buffer = materialOut->primaryBuffer.buffer,
                .offset = uboBinding.offset,
                .range = baseUBOSize
            };

            VkWriteDescriptorSet descriptorWrite = {
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .dstSet = uboBinding.descriptorSet->sets[0],
                .dstBinding = 0,
                .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                .pBufferInfo = &bufferInfo,
                .descriptorCount = 1
            };

            vkUpdateDescriptorSets(system->device, 1, &descriptorWrite, 0, NULL);

            try(dbc_uintMapInsert(&materialOut->offsets, compositeKey, &uboBinding)) {
                goto end;
            }

            offset += baseUBOSize;
        }
    }
end:
    if (code) {
        if (materialOut->offsets.allocator) {
            foreach(DBCVkUBOBinding*, binding, &materialOut->offsets) {
                if (binding->descriptorSet) {
                    dbc_vkFreeDescriptors(system, binding->descriptorSet);
                }
            }

            dbc_uintMapDeinit(&materialOut->offsets);
        }

        if (materialOut->primaryBuffer.buffer) {
            dbc_vkFreeBuffer(system->gpuAllocator, &materialOut->primaryBuffer);
        }

        if (materialOut->materialUBOBuffer) {
            dbc_free(system->base.allocator, materialOut->materialUBOBuffer);
        }

        memset(materialOut, 0, sizeof(*materialOut));
    }

    return code;
}

void dbc_vkMaterialDestroy(DBCVkSystem* system, DBCVkMaterial* material) {
    foreach(DBCVkUBOBinding*, binding, &material->offsets) {
        dbc_vkFreeDescriptors(system, binding->descriptorSet);
    }

    //dbc_vkFreeDescriptors(system, material->poolID, material->offsets.size);
    dbc_uintMapDeinit(&material->offsets);

    dbc_vkFreeBuffer(system->gpuAllocator, &material->primaryBuffer);

    dbc_free(system->base.allocator, material->materialUBOBuffer);
}