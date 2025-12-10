#include "dbc/render/vulkan/vktexture.h"
#include "dbc/render/vulkan/vkrenderer.h"
#include "dbc/render/vulkan/vkwindow.h"

DBCOptNumber computeImageSize(const DBCImageData* data) {
    DBCOptNumber osize;
    switch(data->dimension) {
        case 1: osize = (DBCOptNumber){ .valid = true, .type = DBC_NUMBER_SIZE, .val.size = data->width * data->channels }; break;
        case 2: osize = (DBCOptNumber){ .valid = true, .type = DBC_NUMBER_SIZE, .val.size = data->width * data->height * data->channels }; break;
        case 3: osize = (DBCOptNumber){ .valid = true, .type = DBC_NUMBER_SIZE, .val.size = data->width * data->height * data->depth * data->channels }; break;
        default: osize = (DBCOptNumber){ .code = ERR_ILLEGAL_PARAMS }; break;
    }

    if (osize.val.size == 0) {
        osize.valid = false;
        osize.code = ERR_ILLEGAL_PARAMS;
    }

    return osize;
}

ErrorCode dbc_vkTextureInit(DBCAllocator* alloc, VkRenderer* renderer, VkWindowData* data, const DBCImageData* imageData, VkTexture** texOut) {
    PARAM_CHECK(
        imageData && imageData->data && imageData->dimension <= 3 && imageData->dimension >= 1 && imageData->channels <= 4 && imageData->channels >= 1,
        return ERR_ILLEGAL_PARAMS;
    );

    DBCOptNumber oImgSize = computeImageSize(imageData);
    if (!oImgSize.valid) { return oImgSize.code; }

    ErrorCode code;
    VkResult result;

    if ((code = data->util.ensureTransferBufferSize(data, renderer, oImgSize.val.size))) {
        return code;
    }

    VkTexture* tex = dbc_alloc(alloc, sizeof(VkTexture));
    if (!tex) { return ERR_ALLOC_FAIL; }

    memset(tex, 0, sizeof(*tex));
    tex->alloc = alloc;

    VkImageType imageType;
    VkFormat imageFormat;

    switch(imageData->dimension) {
        case 1: imageType = VK_IMAGE_TYPE_1D; break;
        case 2: imageType = VK_IMAGE_TYPE_2D; break;
        case 3: imageType = VK_IMAGE_TYPE_3D; break;
    }

    switch(imageData->channels) {
        case 1: imageFormat = VK_FORMAT_R8_SRGB; break;
        case 2: imageFormat = VK_FORMAT_R8G8_SRGB; break;
        case 3: imageFormat = VK_FORMAT_R8G8B8_SRGB; break;
        case 4: imageFormat = VK_FORMAT_R8G8B8A8_SRGB; break;
    }

    VkAllocCreateInfo allocCreateInfo = {
        .location = VK_MEMORY_LOCATION_DEVICE,
        .image = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
            .imageType = imageType,
            .extent = {
                .width = imageData->width,
                .height = imageData->height == 0 ? 1 : imageData->height,
                .depth = imageData->depth == 0 ? 1 : imageData->depth
            },
            .mipLevels = 1,
            .arrayLayers = 1,
            .format = imageFormat,
            .tiling = VK_IMAGE_TILING_OPTIMAL,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
            .usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
            .samples = VK_SAMPLE_COUNT_1_BIT
        }
    };

    if ((code = renderer->gpuAllocator->allocImage(renderer->gpuAllocator, &allocCreateInfo, &tex->image))) {
        dbc_free(tex->alloc, tex);
        return code;
    }


    void* transferBuf;
    if ((result = vkMapMemory(
        renderer->global.device,
        data->windowState.transferBuffer.allocation.deviceMemory,
        data->windowState.transferBuffer.allocation.offset,
        data->windowState.transferBuffer.allocation.size,
        0,
        &transferBuf
    )) != VK_SUCCESS) {
        renderer->gpuAllocator->freeImage(renderer->gpuAllocator, &tex->image);
        dbc_free(tex->alloc, tex);
        return dbc_vkErrToDBCErr(result);
    }

    memcpy(transferBuf, imageData->data, oImgSize.val.size);
    vkUnmapMemory(renderer->global.device, data->windowState.transferBuffer.allocation.deviceMemory);


    VkCommandBufferBeginInfo beginInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
    };

    vkBeginCommandBuffer(data->windowState.transferCmdBuffer, &beginInfo);

    VkImageMemoryBarrier transferFormatBarrier = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = tex->image.image,
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = 1
        },
        .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT
    };

    vkCmdPipelineBarrier(
        data->windowState.transferCmdBuffer,
        VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        0,
        0, NULL,
        0, NULL,
        1, &transferFormatBarrier
    );

    VkBufferImageCopy region = {
        .bufferOffset = 0,
        .bufferRowLength = 0,
        .bufferImageHeight = 0,
        .imageSubresource = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .mipLevel = 0,
            .baseArrayLayer = 0,
            .layerCount = 1
        },
        .imageOffset = { 0, 0, 0},
        .imageExtent = {
            .width = imageData->width,
            .height = imageData->height == 0 ? 1 : imageData->height,
            .depth = imageData->depth == 0 ? 1 : imageData->depth
        }
    };

    vkCmdCopyBufferToImage(
        data->windowState.transferCmdBuffer,
        data->windowState.transferBuffer.buffer,
        tex->image.image,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        1,
        &region
    );

    VkImageMemoryBarrier readFormatBarrier = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = tex->image.image,
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = 1
        },
        .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
        .dstAccessMask = VK_ACCESS_SHADER_READ_BIT
    };

    vkCmdPipelineBarrier(
        data->windowState.transferCmdBuffer,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
        0,
        0, NULL,
        0, NULL,
        1, &readFormatBarrier
    );

    vkEndCommandBuffer(data->windowState.transferCmdBuffer);

    VkSubmitInfo submitInfo = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .commandBufferCount = 1,
        .pCommandBuffers = &data->windowState.transferCmdBuffer
    };

    if ((result = vkQueueSubmit(renderer->global.graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE))) {
        renderer->gpuAllocator->freeImage(renderer->gpuAllocator, &tex->image);
        dbc_free(tex->alloc, tex);
        return dbc_vkErrToDBCErr(result);
    }

    vkQueueWaitIdle(renderer->global.graphicsQueue);

    VkImageViewType viewType;

    switch(imageData->dimension) {
        case 1: viewType = VK_IMAGE_VIEW_TYPE_1D; break;
        case 2: viewType = VK_IMAGE_VIEW_TYPE_2D; break;
        case 3: viewType = VK_IMAGE_VIEW_TYPE_3D; break;
    }

    VkImageViewCreateInfo viewCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = tex->image.image,
        .viewType = viewType,
        .format = imageFormat,
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = 1
        }
    };

    if ((result = vkCreateImageView(renderer->global.device, &viewCreateInfo, renderer->global.cpualloc, &tex->view)) != VK_SUCCESS) {
        renderer->gpuAllocator->freeImage(renderer->gpuAllocator, &tex->image);
        dbc_free(tex->alloc, tex);
        return dbc_vkErrToDBCErr(result);
    }

    *texOut = tex;
    return ERR_SUCCESS;
}
