#include "dbc/render/vulkan/vkmaterial.h"
#include "dbc/render/vulkan/vkrenderer.h"
#include "dbc/render/vulkan/vkshader.h"

ErrorCode dbc_vkMaterialSetUniform(VkMaterial* self, VkRenderer* renderer, strview name, void* data, size_t dataLen) {
    VkShader* shader = renderer->assetStorage.getShader(&renderer->assetStorage, self->shader);
    if (!shader) { return ERR_NO_SHADER; }

    DBC_SCRATCH_PUSH();
    strbuf namebuf = dbc_strbufInit(dbc_scratchAllocator());

    const VkShaderLocation* set = NULL;
    const VkShaderLocation* binding = NULL;

    dbc_strviewShiftUntil(&name, &namebuf, ".");
    dbc_strviewPopChar(&name);

    const VkShaderLocation* materialSet = &shader->descriptorSets[VK_SHADER_MATERIAL_SET_INDEX];
    if (materialSet->type == VK_SHADER_LOCATION_NONE) {
        return ERR_INVALID_STATE;
    }

    for(size_t j = 0; j < materialSet->childCount; j++) {
        const VkShaderLocation* curBinding = &materialSet->children[j];

        if (dbc_strequalStrToStrbuf(curBinding->name, &namebuf)) {
            set = materialSet;
            binding = curBinding;
            goto found;
        }
    }

    DBC_SCRATCH_POP();
    return ERR_NO_MATCH;

found:
    DBC_ASSERT(
        set->type == VK_SHADER_LOCATION_SET && binding->type == VK_SHADER_LOCATION_BINDING,
        "Not a valid set/binding combo"
    );

    DBC_ASSERT(
        set->as.set.id == self->ubo.set && binding->as.binding.id == self->ubo.binding,
        "Requested uniform is not in the material's UBO buffer"
    );

    const VkShaderLocation* location = binding;

    while(name.len > 0) {
        dbc_strbufClear(&namebuf);
        dbc_strviewShiftUntil(&name, &namebuf, ".");
        dbc_strviewPopChar(&name);

        for(size_t i = 0; i < location->childCount; i++) {
            if (dbc_strequalStrToStrbuf(location->children[i].name, &namebuf)) {
                location = &location->children[i];
                break;
            }
        }
    }

    if (dataLen != location->size) {
        dbc_logWrite(renderer->vklog, DBC_LOGLEVEL_WARN, "Aborting UBO write, sizes don't match");
        DBC_SCRATCH_POP();
        return ERR_NO_MATCH;
    }

    uint8_t* mem = self->ubo.data;
    memcpy(mem + location->offset, data, dataLen);

    self->ubo.generation++;

    DBC_SCRATCH_POP();
    return ERR_SUCCESS;
}

void dbc_vkMaterialDeinit(VkMaterial* self, VkRenderer* renderer) {
    dbc_free(self->alloc, self->ubo.data);
    dbc_free(self->alloc, self);
}


ErrorCode dbc_vkMaterialNullSetUniform(VkMaterial* self, VkRenderer* renderer, strview name, void* data, size_t dataLen) {
    return ERR_NO_MATCH;
}

ErrorCode dbc_vkMaterialInit(VkRenderer* renderer, ResourceHandle shaderHandle, ResourceHandle* texes, size_t texcount, VkMaterial** matOut) {
    const VkShader* shader = renderer->assetStorage.getShader(&renderer->assetStorage, shaderHandle);
    if (!shader) { return ERR_NO_SHADER; }

    VkMaterial* mat = dbc_alloc(renderer->alloc, sizeof(VkMaterial));
    if (!mat) { return ERR_ALLOC_FAIL; }

    memset(mat, 0, sizeof(*mat));

    mat->alloc = renderer->alloc;
    mat->shader = shaderHandle;

    mat->deinit = dbc_vkMaterialDeinit;

    ErrorCode code;
    if (texcount > 0) {
        if (!texes) { code = ERR_ILLEGAL_PARAMS; goto fail;}

        memcpy(mat->textures, texes, texcount * sizeof(*texes));
        mat->texCount = texcount;
    }

    const VkShaderLocation* materialSet = &shader->descriptorSets[VK_SHADER_MATERIAL_SET_INDEX];
    if (materialSet->type == VK_SHADER_LOCATION_NONE) {
        mat->setUniform = dbc_vkMaterialNullSetUniform;
        *matOut = mat;
        return ERR_SUCCESS;
    }

    if (materialSet->childCount > 1) {
        size_t uboCount = 0;

        for(size_t i = 0; i < materialSet->childCount; i++) {
            if (materialSet->children[i].type == VK_SHADER_LOCATION_BINDING && materialSet->children[i].as.binding.type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER) {
                uboCount++;
            }
        }

        if (uboCount > 1) {
            code = ERR_PARSE_FAIL;
            dbc_logWrite(renderer->vklog, DBC_LOGLEVEL_ERROR, "Material can't have more than one UBO in the material set");
            goto fail;
        }
    }


    size_t uboIndex = 0;

    for (size_t i = 0; i < materialSet->childCount; i++) {
        const VkShaderLocation* binding = &materialSet->children[i];

        if (binding->as.binding.type != VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER) { continue; }

        mat->ubo.size = binding->size;
        mat->ubo.set = materialSet->as.set.id;
        mat->ubo.binding = binding->as.binding.id;

        if (!((mat->ubo.data = dbc_alloc(mat->alloc, mat->ubo.size)))) {
            code = ERR_ALLOC_FAIL;
            goto fail;
        }

        memset(mat->ubo.data, 0, mat->ubo.size);
    }

    mat->ubo.generation = 1;
    mat->setUniform = dbc_vkMaterialSetUniform;
    *matOut = mat;
    return ERR_SUCCESS;

fail:
    dbc_free(mat->alloc, mat);
    return code;
}
