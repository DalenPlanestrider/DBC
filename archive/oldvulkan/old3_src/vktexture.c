#include "dbc/render/vulkan/vktexture.h"
#include "dbc/render/vulkan/vksystem.h"


ErrorCode dbc_vkTextureCreate(DBCVkSystem* system, const DBCVkTextureCreateInfo* info, DBCVkTexture* texOut) {
    // TODO: transition this to a less sync-heavy approach
    VkResult result;
    ErrorCode code;

    DBCVkAllocationInfo allocationInfo = {
        .imageDimensions = {
            .width = info->imageData.width,
            .height = info->imageData.height,
            .depth = info->imageData.depth
        },
        .imageUsage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        .imageChannels = info->imageData.channels,
    };

    VkImageViewCreateInfo viewCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = 1
        }
    };

    size_t muls[] = {
        info->imageData.width == 0 ? 1 : info->imageData.width,
        info->imageData.height == 0 ? 1 : info->imageData.height,
        info->imageData.depth == 0 ? 1 : info->imageData.depth,
        info->imageData.channels
    };

    size_t dimension = info->imageData.dimension;

    if (info->imageData.dimension == 0) {
        if (info->imageData.depth && info->imageData.height && info->imageData.width) { dimension = 3; }
        else if (info->imageData.height && info->imageData.width) { dimension = 2; }
        else if (info->imageData.width) { dimension = 1; }
        else {
            return ERR_ILLEGAL_PARAMS;
        }
    }

    switch(dimension) {
        case 1: viewCreateInfo.viewType = VK_IMAGE_VIEW_TYPE_1D; break;
        case 2: viewCreateInfo.viewType = VK_IMAGE_VIEW_TYPE_2D; break;
        case 3: viewCreateInfo.viewType = VK_IMAGE_VIEW_TYPE_3D; break;
        default: return ERR_ILLEGAL_PARAMS;
    }

    switch(info->imageData.channels) {
        case 1: viewCreateInfo.format = VK_FORMAT_R8_SRGB; break;
        case 2: viewCreateInfo.format = VK_FORMAT_R8G8_SRGB; break;
        case 3: viewCreateInfo.format = VK_FORMAT_R8G8B8_SRGB; break;
        case 4: viewCreateInfo.format = VK_FORMAT_R8G8B8A8_SRGB; break;
        default: return ERR_ILLEGAL_PARAMS;
    }

    size_t bytes = muls[0] * muls[1] * muls[2] * muls[3];
    void* map = NULL;

    if (bytes > system->transferBuffer.allocation.size) {
        if ((code = dbc_vkResizeTransferBuffer(system, bytes))) {
            goto end;
        }
    }

    if ((code = dbc_vkAllocImage(system->gpuAllocator, &allocationInfo, &texOut->image))) {
        goto end;
    }

    if ((code = dbc_vkImageTransition(system, &texOut->image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL))) {
        goto end;
    }

    if ((code = dbc_vkMapBuffer(system->gpuAllocator, &system->transferBuffer, &map))) {
        goto end;
    }

    memcpy(map, info->imageData.data, bytes);

    dbc_vkUnmapBuffer(system->gpuAllocator, &system->transferBuffer);
    map = NULL;

    DBCVkImageTransfer transfer = {
        .dst = &texOut->image,
        .source = &system->transferBuffer,
        .dstExtent = allocationInfo.imageDimensions,
    };

    if ((code = dbc_vkImageTransfer(system, &transfer))) {
        goto end;
    }

    if ((code = dbc_vkImageTransition(system, &texOut->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL))) {
        goto end;
    }

    viewCreateInfo.image = texOut->image.image;

    if ((result = vkCreateImageView(system->device, &viewCreateInfo, system->cpuAllocator, &texOut->view))) {
        code = dbc_vkErrToDBCErr(result);
        goto end;
    }

    VkSamplerCreateInfo samplerCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter = VK_FILTER_LINEAR,
        .minFilter = VK_FILTER_LINEAR,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .anisotropyEnable = system->physicalDeviceInfo.features.samplerAnisotropy ? VK_TRUE : VK_FALSE,
        .maxAnisotropy = system->physicalDeviceInfo.properties.limits.maxSamplerAnisotropy,
        .borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK,
        .unnormalizedCoordinates = VK_FALSE,
        .compareEnable = VK_FALSE,
        .compareOp = VK_COMPARE_OP_ALWAYS,
        .mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
        .mipLodBias = 0.0f,
        .minLod = 0.0f,
        .maxLod = 0.0f
    };

    if ((result = vkCreateSampler(system->device, &samplerCreateInfo, system->cpuAllocator, &texOut->sampler))) {
        code = dbc_vkErrToDBCErr(result);
        goto end;
    }

    texOut->width = info->imageData.width;
    texOut->height = info->imageData.height;
    texOut->depth = info->imageData.depth;
    texOut->channels = info->imageData.channels;
    texOut->layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

end:
    if (code) {
        if (texOut->view) { vkDestroyImageView(system->device, texOut->view, system->cpuAllocator); texOut->view = VK_NULL_HANDLE; }
        if (texOut->image.image) { dbc_vkFreeImage(system->gpuAllocator, &texOut->image); }
    }

    return code;
}




void dbc_vkTextureDestroy(DBCVkSystem* system, DBCVkTexture* tex) {
    if (tex->sampler) { vkDestroySampler(system->device, tex->sampler, system->cpuAllocator); }
    if (tex->view) { vkDestroyImageView(system->device, tex->view, system->cpuAllocator); tex->view = VK_NULL_HANDLE; }
    if (tex->image.image) { dbc_vkFreeImage(system->gpuAllocator, &tex->image); }
    memset(tex, 0, sizeof(*tex));
}
