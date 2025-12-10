#include "dbc/render/vulkan/vkfont.h"
#include "dbc/render/vulkan/vksystem.h"

ErrorCode dbc_vkFontCreate(DBCVkSystem* system, DBCVkFont* font, const DBCVkTextureCreateInfo* data) {
    ErrorCode code;
    VkResult result;

    if ((code = dbc_vkTextureCreate(system, data, &font->texture))) {
        goto end;
    }

    DBC_ASSERT(system->fontTextureDescriptorLayout != VK_NULL_HANDLE, "Font texture descriptor layout not valid");


    VkDescriptorSetAllocateInfo allocateInfo = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorSetCount = 1,
        .pSetLayouts = &system->fontTextureDescriptorLayout
    };

    DBCVkDescriptorSetArray* set = dbc_vkAllocateDescriptors(system, &allocateInfo);
    if (!set) {
        VK_ERROR(system->vklog, "Failed to allocate font texture descriptor set");
        code = ERR_CASCADING;
        goto end;
    }

    font->descriptorSet = set;

    DBC_ASSERT(font->texture.sampler != VK_NULL_HANDLE, "Font has invalid sampler");

    VkDescriptorImageInfo imageInfo = {
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        .imageView = font->texture.view,
        .sampler = font->texture.sampler
    };

    VkWriteDescriptorSet descriptorWrite = {
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet = font->descriptorSet->sets[0],
        .dstBinding = 1,
        .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .descriptorCount = 1,
        .pImageInfo = &imageInfo,
    };

    vkUpdateDescriptorSets(system->device, 1, &descriptorWrite, 0, NULL);

end:
    return code;
}

void dbc_vkFontDestroy(DBCVkSystem* system, DBCVkFont* font) {
    dbc_fontDestroy(font->font);
    dbc_vkTextureDestroy(system, &font->texture);
    dbc_vkFreeDescriptors(system, font->descriptorSet);

    if (font->poolid) {
        dbc_vkFreeDescriptors(system, font->descriptorSet);
        font->descriptorSet = NULL;
    }

    memset(font, 0, sizeof(*font));
}