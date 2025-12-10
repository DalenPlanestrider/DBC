#include "dbc/render/vulkan/vkrendersource.h"
#include "dbc/render/vulkan/vksystem.h"
#include "dbc/render/vulkan/vklog.h"
#include "dbc/render/vulkan/vkrendertarget.h"
#include "dbc/render/vulkan/vkresource.h"




ErrorCode dbc_vkSourceInit(DBCVkSystem* system, DBCRenderBuilder* builder, size_t index, DBCVkRenderSource* src) {
    static const uint32_t DEFAULT_BUFFERING_COUNT = 2;
    static const float DEFAULT_DEPTH = 10.0f;

    DBC_SCRATCH_PUSH();
    ErrorCode code = ERR_SUCCESS;
    VkResult result;

    DBCRenderSourceData* srcData = &builder->renderSources[index];

    memset(src, 0, sizeof(*src));

    bool requiresSwapchain = false;
    DBCVkRenderTarget* windowTarget = NULL;

    for (size_t i = 0; i < arraylen(builder->renderTargets); i++) {
        if (builder->renderTargets[i].type == DBC_RENDERTARGET_TYPE_NONE) { break; }

        if (builder->renderTargets[i].sourceID == index) {
            if (builder->renderTargets[i].type == DBC_RENDERTARGET_TYPE_WINDOW) {
                requiresSwapchain = true;
                windowTarget = &system->renderTargets[i];
                break;
            }
        }
    }

    if (srcData->allowAlpha) { src->flags |= DBCVK_SOURCE_FLAG_ALLOWS_ALPHA; }

    src->desiredImages = srcData->frameBufferCount != 0 ? srcData->frameBufferCount : DEFAULT_BUFFERING_COUNT;
    src->maxFrames = srcData->frameBufferCount != 0 ? srcData->frameBufferCount : DEFAULT_BUFFERING_COUNT;
    src->attachmentFlags = dbc_vkSourceAttachmentFromDBCSourceAttachment(srcData->attachments);
    src->base.parent = (DBCRenderSystem*)system;
    src->id = index;
    src->depth = srcData->depth != 0.0f ? srcData->depth : DEFAULT_DEPTH;

    DBC_ASSERT(src->attachmentFlags == DBCVK_ATTACHMENT_COLOR, "Non-color attachments not yet supported");

    VkCommandPoolCreateInfo commandPoolCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT
    };

    if ((result = vkCreateCommandPool(system->device, &commandPoolCreateInfo, system->cpuAllocator, &src->commandPool)) != VK_SUCCESS) {
        code = dbc_vkErrToDBCErr(result);
        VK_ERROR(system, "Failed to create command pool for source {size_t}: {code}", index, code);
        goto end;
    }

    if (requiresSwapchain) {
        src->flags |= DBCVK_SOURCE_FLAG_USES_SWAPCHAIN | DBCVK_SOURCE_FLAG_DYNAMIC_SIZE;

        uint32_t minImages = system->physicalDeviceInfo.surfaceCapabilities.minImageCount;
        uint32_t maxImages = system->physicalDeviceInfo.surfaceCapabilities.maxImageCount;

        maxImages = MAX(maxImages, src->desiredImages);
        maxImages = MAX(maxImages, minImages);

        VkSwapchainCreateInfoKHR swapchainInfo = {
            .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
            .surface = windowTarget->as.windowData.surface,
            .minImageCount = CLAMP(src->desiredImages, minImages, maxImages),
            .imageFormat = windowTarget->as.windowData.surfaceFormat.format,
            .imageColorSpace = windowTarget->as.windowData.surfaceFormat.colorSpace,
            .imageExtent = windowTarget->as.windowData.swapExtent,
            .imageArrayLayers = 1,
            .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
            .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
            .preTransform = system->physicalDeviceInfo.surfaceCapabilities.currentTransform,
            .compositeAlpha = srcData->allowAlpha ? VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR : VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
            .presentMode = windowTarget->as.windowData.presentMode,
            .clipped = VK_TRUE,
            .oldSwapchain = VK_NULL_HANDLE
        };

        uint32_t queueFamilyIndices[] = { system->physicalDeviceInfo.graphicsFamily, system->physicalDeviceInfo.presentFamily };
        if (queueFamilyIndices[0] != queueFamilyIndices[1]) {
            swapchainInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
            swapchainInfo.queueFamilyIndexCount = 2;
            swapchainInfo.pQueueFamilyIndices = queueFamilyIndices;
        }

        if ((result = vkCreateSwapchainKHR(system->device, &swapchainInfo, system->cpuAllocator, &src->swapchain)) != VK_SUCCESS) {
            code = dbc_vkErrToDBCErr(result);
            VK_ERROR(system, "Failed to create swapchain for source {size_t}: {vkresult} - {code}", index, code);
            goto end;
        }

        uint32_t imageCount;
        VkImage* swapImages;

        vkGetSwapchainImagesKHR(system->device, src->swapchain, &imageCount, NULL);

        swapImages = dbc_alloc(dbc_scratchAllocator(), imageCount * sizeof(*swapImages));
        if (!swapImages) {
            code = ERR_ALLOC_FAIL;
            VK_ERROR(system, "Failed to allocate temp swapchain image array for source {size_t}: {code}", index, code);
            goto end;
        }

        vkGetSwapchainImagesKHR(system->device, src->swapchain, &imageCount, swapImages);

        src->framebuffers = dbc_alloc(system->base.allocator, imageCount * sizeof(*src->framebuffers));
        if (!src->framebuffers) {
            code = ERR_ALLOC_FAIL;
            VK_ERROR(system, "Failed to allocate framebuffers for source {size_t}: {code}", index, code);
            goto end;
        }

        memset(src->framebuffers, 0, imageCount * sizeof(*src->framebuffers));
        src->framebufferCount = imageCount;

        for (size_t i = 0; i < imageCount; i++) {
            DBCVkFramebuffer* fb = &src->framebuffers[i];

            fb->attachmentFlags = src->attachmentFlags;
            fb->attachments[DBCVK_ATTACHMENT_COLOR_INDEX] = swapImages[i];
            fb->formats[DBCVK_ATTACHMENT_COLOR_INDEX] = windowTarget->as.windowData.surfaceFormat.format;

            VkCommandBufferAllocateInfo bufferAllocateInfo = {
                .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
                .commandPool = src->commandPool,
                .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
                .commandBufferCount = 1
            };

            if ((result = vkAllocateCommandBuffers(system->device, &bufferAllocateInfo, &fb->commandBuffer)) != VK_SUCCESS) {
                code = dbc_vkErrToDBCErr(result);
                VK_ERROR(system, "Failed to allocate command buffer for source {size_t}: {vkresult} - {code}", index, code);
                goto end;
            }

            for (size_t j = 0; j < DBCVK_MAX_ATTACHMENTS; j++) {
                if (!(1u << j & fb->attachmentFlags)) {
                    continue;
                }

                VkImageAspectFlagBits aspectFlag = 0;
                switch(j) {
                    case DBCVK_ATTACHMENT_COLOR_INDEX: aspectFlag = VK_IMAGE_ASPECT_COLOR_BIT; break;
                    case DBCVK_ATTACHMENT_DEPTH_STENCIL_INDEX: aspectFlag = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT; break;
                    default:
                        code = ERR_UNHANDLED_CASE;
                        VK_ERROR(system, "Unhandled attachment type {size_t} for source {size_t}: {code}", j, index, code);
                        goto end;
                }

                VkImageViewCreateInfo viewInfo = {
                    .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                    .image = fb->attachments[j],
                    .viewType = VK_IMAGE_VIEW_TYPE_2D,
                    .format = fb->formats[j],
                    .components = {
                        .r = VK_COMPONENT_SWIZZLE_IDENTITY,
                        .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                        .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                        .a = VK_COMPONENT_SWIZZLE_IDENTITY
                    },
                    .subresourceRange = {
                        .aspectMask = aspectFlag,
                        .baseMipLevel = 0,
                        .levelCount = 1,
                        .baseArrayLayer = 0,
                        .layerCount = 1
                    }
                };

                if ((result = vkCreateImageView(system->device, &viewInfo, system->cpuAllocator, &fb->views[j])) != VK_SUCCESS) {
                    code = dbc_vkErrToDBCErr(result);
                    VK_ERROR(system, "Failed to create image view for source {size_t}: {code}", index, code);
                    goto end;
                };

            }
        }
    }
    else {
        VK_ERROR(system, "Window-less rendering not yet implemented");
        code = ERR_NOT_IMPLEMENTED;
        goto end;
    }

    src->available = dbc_alloc(system->base.allocator, src->maxFrames * sizeof(*src->available));
    src->finished = dbc_alloc(system->base.allocator, src->maxFrames * sizeof(*src->finished));
    src->inFlight = dbc_alloc(system->base.allocator, src->maxFrames * sizeof(*src->inFlight));

    if (!src->available || !src->finished || !src->inFlight) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(system, "Failed to allocate fence/semaphore buffers for source {size_t}: {code}", index, code);
        goto end;
    }


    for (size_t i = 0; i < src->maxFrames; i++) {
        VkSemaphoreCreateInfo semaphoreCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
        };

        VkFenceCreateInfo fenceCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
            .flags = VK_FENCE_CREATE_SIGNALED_BIT
        };

        if ((result = vkCreateSemaphore(system->device, &semaphoreCreateInfo, system->cpuAllocator, &src->available[i])) != VK_SUCCESS) {
            code = dbc_vkErrToDBCErr(result);
            VK_ERROR(system, "Failed to create available semaphore for source {size_t}: {code}", index, code);
            goto end;
        }

        if ((result = vkCreateSemaphore(system->device, &semaphoreCreateInfo, system->cpuAllocator, &src->finished[i])) != VK_SUCCESS) {
            code = dbc_vkErrToDBCErr(result);
            VK_ERROR(system, "Failed to create finished semaphore for source {size_t}: {code}", index, code);
        }

        if ((result = vkCreateFence(system->device, &fenceCreateInfo, system->cpuAllocator, &src->inFlight[i])) != VK_SUCCESS) {
            code = dbc_vkErrToDBCErr(result);
            VK_ERROR(system, "Failed to create in-flight fence for source {size_t}: {code}", index, code);
            goto end;
        }
    }
end:
    DBC_SCRATCH_POP();
    return code;
}

void dbc_vkSourceDeinit(DBCVkRenderSource* source) {
    DBCVkSystem* system = (DBCVkSystem*)source->base.parent;

    for (size_t i = 0; i < source->framebufferCount; i++) {
        DBCVkFramebuffer* fb = &source->framebuffers[i];

        for (size_t j = 0; j < DBCVK_MAX_ATTACHMENTS; j++) {
            if (fb->views[j] != VK_NULL_HANDLE) {
                vkDestroyImageView(system->device, fb->views[j], system->cpuAllocator);
            }

            if (fb->commandBuffer != VK_NULL_HANDLE) {
                vkFreeCommandBuffers(system->device, source->commandPool, 1, &fb->commandBuffer);
            }
        }
    }

    if (source->swapchain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(system->device, source->swapchain, system->cpuAllocator);
    }

    for (size_t i = 0; i < source->maxFrames; i++) {
        vkDestroySemaphore(system->device, source->available[i], system->cpuAllocator);
        vkDestroySemaphore(system->device, source->finished[i], system->cpuAllocator);
        vkDestroyFence(system->device, source->inFlight[i], system->cpuAllocator);
    }

    dbc_free(system->base.allocator, source->available);
    source->available = NULL;

    dbc_free(system->base.allocator, source->finished);
    source->finished = NULL;

    dbc_free(system->base.allocator, source->inFlight);
    source->inFlight = NULL;

    dbc_free(system->base.allocator, source->framebuffers);
    source->framebuffers = NULL;
    source->framebufferCount = 0;

    source->swapchain = VK_NULL_HANDLE;

    memset(source, 0, sizeof(*source));
}

DBCVkFramebuffer* dbc_vkSourceCurrentFrame(const DBCVkRenderSource* source) {
    DBC_ASSERT(source, "Passed a null source ya dingus");
    if (source->flags & DBCVK_SOURCE_FLAG_USES_SWAPCHAIN) {
        return &source->framebuffers[source->fbIndex];
    }
    else {
        DBC_ASSERT(false, "Non-swapchain based frame acquisition not yet implemented");
    }

    return NULL;
}

DBCVkFramebuffer* dbc_vkSourceStartFrame(DBCVkRenderSource* source) {
    DBCVkSystem* system = (DBCVkSystem*)source->base.parent;

    DBCVkFramebuffer* fb = NULL;

    if (source->flags & DBCVK_SOURCE_FLAG_USES_SWAPCHAIN) {
        vkWaitForFences(system->device, 1, &source->inFlight[source->curFrame], VK_TRUE, UINT64_MAX);
        vkResetFences(system->device, 1, &source->inFlight[source->curFrame]);

        vkAcquireNextImageKHR(system->device, source->swapchain, UINT64_MAX, source->available[source->curFrame], VK_NULL_HANDLE, &source->fbIndex);

        fb = &source->framebuffers[source->fbIndex];
    }
    else {
        DBC_ASSERT(false, "Non-swapchain based frame accquisition not yet implemented");
    }

    /*
    if (fb) {
        fb->state.material = DBC_INVALID_RESOURCE;
        fb->state.shader = DBC_INVALID_RESOURCE;
        fb->state.mesh = DBC_INVALID_RESOURCE;

        for(size_t i = 0; i < DBCVK_MATERIAL_MAX_TEXTURES; i++) { fb->state.textures[i] = DBC_INVALID_RESOURCE; }
    }
    */

    return fb;
}

void dbc_vkSourceEndFrame(DBCVkRenderSource* source) {
    if (source) {
        source->curFrame = (source->curFrame + 1) % source->maxFrames;
    }
}

ErrorCode dbc_vkSourceWaitIdle(DBCVkRenderSource* source) {
    DBCVkSystem* system = (DBCVkSystem*)source->base.parent;

    return dbc_vkErrToDBCErr(
        vkWaitForFences(system->device, source->maxFrames, source->inFlight, VK_TRUE, UINT64_MAX)
    );
}

ErrorCode dbc_vkFramebufferTransitionFormat(
    DBCVkFramebuffer* framebuffer,
    DBCVkSourceAttachments attachments,
    DBCVkFramebufferLayout framebufferLayout
) {
    PARAM_CHECK(framebuffer, return ERR_ILLEGAL_PARAMS; );

    VkImageMemoryBarrier barriers[DBCVK_MAX_ATTACHMENTS];
    uint32_t barrierCount = 0;

    for(size_t i = 0; i < DBCVK_MAX_ATTACHMENTS; i++) {
        DBCVkSourceAttachments flag = (1u << i);

        if (framebuffer->attachmentFlags & flag && attachments & flag) {
            VkImageLayout initialLayout = framebuffer->layouts[i];
            VkImageLayout targetLayout;
            VkAccessFlags accessFlags = 0;
            VkImageAspectFlagBits imageAspectFlagBits = 0;

            switch(framebufferLayout) {
                case DBCVK_FRAMEBUFFER_FORMAT_UNDEFINED: targetLayout = VK_IMAGE_LAYOUT_UNDEFINED; break;
                case DBCVK_FRAMEBUFFER_FORMAT_PRESENT: targetLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR; break;
                case DBCVK_FRAMEBUFFER_FORMAT_ATTACHMENT_OPTIMAL:
                    switch(i) {
                        case DBCVK_ATTACHMENT_COLOR_INDEX: targetLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; break;
                        case DBCVK_ATTACHMENT_DEPTH_STENCIL_INDEX: targetLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL; break;
                        default:
                            return ERR_UNHANDLED_CASE;
                    }
                    break;
                default:
                    return ERR_UNHANDLED_CASE;
            }

            // No transition required if they're already in that format
            if (initialLayout == targetLayout) {
                continue;
            }

            switch(i) {
                case DBCVK_ATTACHMENT_COLOR_INDEX:
                    accessFlags = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
                    imageAspectFlagBits = VK_IMAGE_ASPECT_COLOR_BIT;
                    break;
                case DBCVK_ATTACHMENT_DEPTH_STENCIL_INDEX:
                    accessFlags = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
                    imageAspectFlagBits = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
                    break;
                default:
                    return ERR_UNHANDLED_CASE;
            }

            barriers[barrierCount++] = (VkImageMemoryBarrier){
                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
                .oldLayout = initialLayout,
                .newLayout = targetLayout,
                .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                .image = framebuffer->attachments[i],
                .subresourceRange = {
                    .aspectMask = imageAspectFlagBits,
                    .levelCount = 1,
                    .layerCount = 1
                },
                .dstAccessMask = framebufferLayout == DBCVK_FRAMEBUFFER_FORMAT_PRESENT ? 0 : accessFlags,
                .srcAccessMask = accessFlags
            };

            framebuffer->layouts[i] = targetLayout;
        }
    }

    if (barrierCount == 0) {
        return ERR_SUCCESS;
    }

    VkPipelineStageFlags srcStageFlags = 0;
    VkPipelineStageFlags dstStageFlags = 0;

    if (attachments & DBCVK_ATTACHMENT_COLOR) {
        srcStageFlags |= VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        dstStageFlags |= VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    }

    if (attachments & DBCVK_ATTACHMENT_DEPTH_STENCIL) {
        srcStageFlags |= VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
        dstStageFlags |= VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    }

    if (framebufferLayout == DBCVK_FRAMEBUFFER_FORMAT_PRESENT) {
        dstStageFlags |= VK_PIPELINE_STAGE_TRANSFER_BIT;
    }

    vkCmdPipelineBarrier(
        framebuffer->commandBuffer,
        srcStageFlags,
        dstStageFlags,
        0,
        0, NULL,
        0, NULL,
        barrierCount, barriers
    );

    return ERR_SUCCESS;
}



ErrorCode dbc_vkSourceResizeWindow(DBCVkSystem* system, DBCVkRenderSource* source, DBCVkRenderTarget* target, uint32_t width, uint32_t height) {
    if (!(source->flags & DBCVK_SOURCE_FLAG_USES_SWAPCHAIN)) { return ERR_LOGIC_TRAP; }

    VkResult result;
    ErrorCode code = ERR_SUCCESS;

    if ((code = dbc_vkSourceWaitIdle(source))) {
        return code;
    }

    DBC_SCRATCH_PUSH();

    // Checking the bounds and clamping here cause X resizes are sorta asynchronous, so
    // you have to prevent a race condition by not resizing the surface before the window
    VkSurfaceCapabilitiesKHR capabilities;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(system->physicalDeviceInfo.physicalDevice, target->as.windowData.surface, &capabilities);

    VkExtent2D newExtent = {
        .width = CLAMP(width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
        .height = CLAMP(height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height)
    };

    uint32_t minImages = system->physicalDeviceInfo.surfaceCapabilities.minImageCount;
    uint32_t maxImages = system->physicalDeviceInfo.surfaceCapabilities.maxImageCount;

    maxImages = MAX(maxImages, source->desiredImages);
    maxImages = MAX(maxImages, minImages);

    VkSwapchainKHR newSwapchain;
    VkSwapchainCreateInfoKHR swapCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .surface = target->as.windowData.surface,
        .minImageCount = CLAMP(source->desiredImages, minImages, maxImages),
        .imageFormat = target->as.windowData.surfaceFormat.format,
        .imageColorSpace = target->as.windowData.surfaceFormat.colorSpace,
        .imageExtent = newExtent,
        .imageArrayLayers = 1,
        .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .preTransform = system->physicalDeviceInfo.surfaceCapabilities.currentTransform,
        .compositeAlpha = source->flags & DBCVK_SOURCE_FLAG_ALLOWS_ALPHA ? VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR : VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR, // Note: check the pre-multiplied flag
        .presentMode = target->as.windowData.presentMode,
        .clipped = VK_TRUE,
        .oldSwapchain = source->swapchain
    };

    if ((result = vkCreateSwapchainKHR(system->device, &swapCreateInfo, system->cpuAllocator, &newSwapchain))) {
        code = dbc_vkErrToDBCErr(result);
        goto end;
    }


    for(size_t i = 0; i < source->framebufferCount; i++) {
        DBCVkFramebuffer* fb = &source->framebuffers[i];
        fb->attachments[DBCVK_ATTACHMENT_COLOR_INDEX] = VK_NULL_HANDLE;
        vkDestroyImageView(system->device, fb->views[DBCVK_ATTACHMENT_COLOR_INDEX], system->cpuAllocator);
    }

    uint32_t swapchainFrameCount = 0;
    VkImage* swapchainImages = NULL;

    vkGetSwapchainImagesKHR(system->device, newSwapchain, &swapchainFrameCount, NULL);

    DBC_ASSERT(swapchainFrameCount == source->framebufferCount, "Swapchain changed frame count, broked :(");

    swapchainImages = dbc_alloc(dbc_scratchAllocator(), swapchainFrameCount * sizeof(*swapchainImages));

    if (!swapchainImages) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(system, "Failed to allocate scratch array for swapchain images");
        goto end;
    }

    vkGetSwapchainImagesKHR(system->device, newSwapchain, &swapchainFrameCount, swapchainImages);

    for(size_t i = 0; i < source->framebufferCount; i++) {
        DBCVkFramebuffer* fb = &source->framebuffers[i];
        fb->attachments[DBCVK_ATTACHMENT_COLOR_INDEX] = swapchainImages[i];
        fb->layouts[DBCVK_ATTACHMENT_COLOR_INDEX] = VK_IMAGE_LAYOUT_UNDEFINED;

        for(size_t j = 0; j < DBCVK_MAX_ATTACHMENTS; j++) {
            if (!(1u << j & fb->attachmentFlags)) {
                continue;
            }

            VkImageAspectFlags aspectFlags;

            switch(1u << j) {
                case DBCVK_ATTACHMENT_COLOR: aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT; break;
                case DBCVK_ATTACHMENT_DEPTH_STENCIL: aspectFlags = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT; break;
                default:
                    DBC_ASSERT(false, "Unhandled attachment flag in framebuffer image view creation");
            }

            VkImageViewCreateInfo createInfo = {
                .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                .image = fb->attachments[j],
                .viewType = VK_IMAGE_VIEW_TYPE_2D,
                .format = fb->formats[j],
                .components = {
                    .r = VK_COMPONENT_SWIZZLE_IDENTITY,
                    .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                    .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                    .a = VK_COMPONENT_SWIZZLE_IDENTITY,
                },
                .subresourceRange = {
                    .aspectMask = aspectFlags,
                    .baseMipLevel = 0,
                    .levelCount = 1,
                    .baseArrayLayer = 0,
                    .layerCount = 1
                }
            };

            if ((result = vkCreateImageView(system->device, &createInfo, system->cpuAllocator, &fb->views[j]))) {
                code = dbc_vkErrToDBCErr(result);
                VK_ERROR(system, "Failed to create image view of framebuffer attachment: {vkresult} {code}", result, code);
                goto end;
            }
        }
    }

    vkDestroySwapchainKHR(system->device, source->swapchain, system->cpuAllocator);
    source->swapchain = newSwapchain;

    target->as.windowData.swapExtent = newExtent;
    source->extent = newExtent;
end:
    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_vkWindowResizeCallback(DBCWindow* window) {
    DBCVkSystem* system = window->renderData;

    for(size_t i = 0; i < system->renderTargetCount; i++) {
        DBCVkRenderTarget* target = &system->renderTargets[i];

        if (target->type == DBC_RENDERTARGET_TYPE_WINDOW && target->as.windowData.window == window) {
            DBCVkRenderSource* src = &system->renderSources[target->source];

            /* TODO: critical to re-add this!
            if (system->state.stateStage != DBCVK_STATE_NONE && system->state.currentSource == src) {
                VK_ERROR(system->vklog, "Can't resize the window we're using! Don't poll mid frame!");
                return ERR_INVALID_STATE;
            }
            */

            return dbc_vkSourceResizeWindow(system, src, target, window->width, window->height);
        }
    }

    return ERR_NO_MATCH;
}
