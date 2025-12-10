#include "dbc/render/vulkan/vksource.h"
#include "dbc/render/vulkan/vksystem.h"

DBCVkFramebuffer* dbc_vkSourceCurrentFrame(const DBCVkRenderSource* source) {
    DBC_ASSERT(source, "Passed a null source ya dingus");
    if (source->flags & DBCVK_SOURCE_FLAG_USES_SWAPCHAIN) {
        return &source->framebuffers[source->fbIndex];
    }
    else {
        DBC_ASSERT(false, "Non-swapchain based frame accquisition not yet implemented");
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

    if (fb) {
        fb->state.material = DBC_INVALID_RESOURCE;
        fb->state.shader = DBC_INVALID_RESOURCE;
        fb->state.mesh = DBC_INVALID_RESOURCE;

        for(size_t i = 0; i < DBCVK_MATERIAL_MAX_TEXTURES; i++) { fb->state.textures[i] = DBC_INVALID_RESOURCE; }
    }

    return fb;
}

void dbc_vkSourceEndFrame(DBCVkRenderSource* source) {
    if (source) {
        source->curFrame = (source->curFrame + 1) % source->maxFrames;
    }
}

ErrorCode dbc_vkFramebufferTransitionFormat(
    DBCVkFramebuffer* framebuffer,
    DBCVkSourceAttachments attachments,
    DBCVkFramebufferLayout framebufferLayout
) {
    PARAM_CHECK(framebuffer, return ERR_ILLEGAL_PARAMS; );

    VkImageMemoryBarrier barriers[DBCVK_ATTACHMENT_COUNT];
    uint32_t barrierCount = 0;

    for(size_t i = 0; i < DBCVK_ATTACHMENT_COUNT; i++) {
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
                .image = framebuffer->attachments[i].image,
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
        return ERR_INVALID_STATE;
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

DBCVkSourceAttachments dbc_vkSourceAttachmentFromDBCSourceAttachment(DBCRenderSourceAttachments attachments) {
    DBCVkSourceAttachments output = DBCVK_ATTACHMENT_NONE;

    for(size_t i = 0; i < DBC_ATTACHMENT_COUNT; i++) {
        DBCRenderSourceAttachments flag = (1u << i);

        if (attachments & flag) {
            switch(flag) {
                case DBC_ATTACHMENT_COLOR: output |= DBCVK_ATTACHMENT_COLOR; break;

                case DBC_ATTACHMENT_DEPTH:
                case DBC_ATTACHMENT_STENCIL:
                    output |= DBCVK_ATTACHMENT_DEPTH_STENCIL;
                    break;
                default:
                    DBC_ASSERT(false, "Attachment flag not handled in attachment -> vkattachment processing");
            }
        }
    }

    return output;
}

ErrorCode dbc_vkSourceWaitIdle(DBCVkRenderSource* source) {
    DBCVkSystem* system = (DBCVkSystem*)source->base.parent;

    return dbc_vkErrToDBCErr(
        vkWaitForFences(system->device, source->maxFrames, source->inFlight, VK_TRUE, UINT64_MAX)
    );
}

ErrorCode dbc_vkSourceResizeWindow(DBCVkSystem* system, DBCVkRenderSource* source, DBCVkWindowState* windowState, uint32_t width, uint32_t height) {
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
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(system->physicalDeviceInfo.device, windowState->surface, &capabilities);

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
        .surface = windowState->surface,
        .minImageCount = CLAMP(source->desiredImages, minImages, maxImages),
        .imageFormat = windowState->surfaceFormat.format,
        .imageColorSpace = windowState->surfaceFormat.colorSpace,
        .imageExtent = newExtent,
        .imageArrayLayers = 1,
        .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .preTransform = system->physicalDeviceInfo.surfaceCapabilities.currentTransform,
        .compositeAlpha = source->flags & DBCVK_SOURCE_FLAG_ALLOWS_ALPHA ? VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR : VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR, // Note: check the pre-multiplied flag
        .presentMode = windowState->presentMode,
        .clipped = VK_TRUE,
        .oldSwapchain = source->swapchain
    };

    if ((result = vkCreateSwapchainKHR(system->device, &swapCreateInfo, system->cpuAllocator, &newSwapchain))) {
        code = dbc_vkErrToDBCErr(result);
        goto end;
    }


    for(size_t i = 0; i < source->framebufferCount; i++) {
        DBCVkFramebuffer* fb = &source->framebuffers[i];
        fb->attachments[DBCVK_ATTACHMENT_COLOR_INDEX].image = VK_NULL_HANDLE;
        vkDestroyImageView(system->device, fb->views[DBCVK_ATTACHMENT_COLOR_INDEX], system->cpuAllocator);
    }

    uint32_t swapchainFrameCount = 0;
    VkImage* swapchainImages = NULL;

    vkGetSwapchainImagesKHR(system->device, newSwapchain, &swapchainFrameCount, NULL);

    DBC_ASSERT(swapchainFrameCount == source->framebufferCount, "Swapchain changed frame count, broked :(");

    if (!((swapchainImages = dbc_alloc(dbc_scratchAllocator(), swapchainFrameCount * sizeof(*swapchainImages))))) {
        code = ERR_ALLOC_FAIL;
        VK_ERROR(system->vklog, "Failed to allocate scratch array for swapchain images");
        goto end;
    }

    vkGetSwapchainImagesKHR(system->device, newSwapchain, &swapchainFrameCount, swapchainImages);

    for(size_t i = 0; i < source->framebufferCount; i++) {
        DBCVkFramebuffer* fb = &source->framebuffers[i];
        fb->attachments[DBCVK_ATTACHMENT_COLOR_INDEX].image = swapchainImages[i];
        fb->layouts[DBCVK_ATTACHMENT_COLOR_INDEX] = VK_IMAGE_LAYOUT_UNDEFINED;

        for(size_t j = 0; j < DBCVK_ATTACHMENT_COUNT; j++) {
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
                .image = fb->attachments[j].image,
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
                VK_ERROR(system->vklog, "Failed to create image view of framebuffer attachment: {vkresult} {code}", result, code);
                goto end;
            }
        }
    }

    vkDestroySwapchainKHR(system->device, source->swapchain, system->cpuAllocator);
    source->swapchain = newSwapchain;

    windowState->swapExtent = newExtent;
    source->extent = newExtent;
end:
    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_vkWindowResizeCallback(DBCWindow* window) {
    DBCVkSystem* system = window->renderData;

    for(size_t i = 0; i < system->windowStateCount; i++) {
        DBCVkWindowState* windowState = &system->windowStates[i];

        if (windowState->window == window) {
            uint32_t tgtID = system->windowStates[i].targetID;
            DBCVkRenderTarget* tgt = &system->renderTargets[tgtID];

            uint32_t srcID = tgt->sourceID;
            DBCVkRenderSource* src = &system->renderSources[srcID];

            if (system->state.stateStage != DBCVK_STATE_NONE && system->state.currentSource == src) {
                VK_ERROR(system->vklog, "Can't resize the window we're using! Don't poll mid frame!");
                return ERR_INVALID_STATE;
            }

            return dbc_vkSourceResizeWindow(system, src, windowState, window->width, window->height);
        }
    }

    return ERR_NO_MATCH;
}