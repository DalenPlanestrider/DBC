#include "dbc/render/vulkan/vkwindow.h"
#include "dbc/render/vulkan/vkrenderer.h"
#include "dbc/render/vulkan/vkshader.h"


#if VK_USE_PLATFORM_XLIB_KHR
//#include "dbc/platform/linux/xlib.h"
#endif

#if VK_USE_PLATFORM_XCB_KHR
#include "dbc/platform/linux/window/xcb.h"
#endif

#if VK_USE_PLATFORM_WAYLAND_KHR
#include "dbc/platform/linux/window/wayland.h"
#endif


static ErrorCode __vkframestateBindMaterial(VkFrameState* self, VkRenderer* renderer, VkWindowData* data, ResourceHandle material) {
    ErrorCode code;

    if (self->currentMaterial == material) { return ERR_SUCCESS; }

    VkMaterial* mat = renderer->assetStorage.getMaterial(&renderer->assetStorage, material);
    if (!mat) { return ERR_NO_MATERIAL; }

    VkShader* shader = renderer->assetStorage.getShader(&renderer->assetStorage, mat->shader);
    if (!shader) { return ERR_NO_SHADER; }

    if (mat->shader != self->currentShader) {
        vkCmdBindPipeline(self->commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, shader->pipeline);

        /* @note: by specifying a negative viewport height, the Y axis of the viewport is flipped,
             * so that it is aligned with the OpenGL convention of +Y being up. This also requires
             * changing the height, so that the viewport is not off the window.
             *
             * This will also reverse the winding order and normals/tangents/bitangents
             *
             * This technically requires the extenison VK_KHR_Maintenance1, but post Vulkan 1.1, this
             * extension became a core part of the standard.
            */

        float swapWidth = (float)data->windowState.swapExtent.width;
        float swapHeight = (float)data->windowState.swapExtent.height;

        #if VK_FLIP_VIEWPORT
        VkViewport viewport = {
            .x = 0,
            .y = swapHeight,
            .width = swapWidth,
            .height = -swapHeight,
            .minDepth = 0.0f,
            .maxDepth = 1.0f
        };
        #else
        VkViewport viewport = {
            .width = swapWidth,
            .height = swapHeight,
            .minDepth = 0.0f,
            .maxDepth = 1.0f
        };
        #endif

        vkCmdSetViewport(self->commandBuffer, 0, 1, &viewport);

        VkRect2D scissor = {
            .extent = data->windowState.swapExtent
        };

        vkCmdSetScissor(self->commandBuffer, 0, 1, &scissor);

        self->currentShader = mat->shader;
    }

    // Indicates we don't have a material UBO for this material, so we can skip all the ubo junk
    if (mat->ubo.size == 0) {
        self->currentMaterial = material;
        return ERR_SUCCESS;
    }

    VkGPUMaterialFrameUBO* frameubo = dbc_bindingSparseArrayAt(&self->materialFrameUBOS, material);

    // A new material, we don't have a UBO for it on this frame, so create one
    if (!frameubo) {
        VkGPUMaterialFrameUBO newubo = {0};

        VkAllocCreateInfo allocCreateInfo = {
            .location = VK_MEMORY_LOCATION_DEVICE,
            .buffer = {
                .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
                .size = mat->ubo.size,
                .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT
            }
        };

        if ((code = renderer->gpuAllocator->allocBuffer(renderer->gpuAllocator, &allocCreateInfo, &newubo.gpuBuffer))) {
            return code;
        }

        VkDescriptorPoolChunk* poolChunk = dbc_stableSparseArrayAt(&data->windowState.descriptorPools, data->windowState.currentPool);

        // If our current descriptor pool is full, create a new one
        if (poolChunk->created == poolChunk->max) {
            /* TODO: at some point, handle cleanup
            foreach(VkDescriptorPoolChunk*, chunk, &data->windowState.descriptorPools) {
                if (chunk->inUse == 0) {

                }
            }
            */

            VkDescriptorPoolChunk newChunk = {0};

            VkDescriptorPoolSize poolSizes[] = {
                {
                    .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                    .descriptorCount = VK_DESCRIPTOR_POOL_MAX_SETS * data->framesInFlight
                },
                {
                    .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                    .descriptorCount = VK_DESCRIPTOR_POOL_MAX_SETS * data->framesInFlight * DBC_MAX_MATERIAL_TEXTURES
                }
            };

            VkDescriptorPoolCreateInfo descriptorPoolCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
                .maxSets = VK_DESCRIPTOR_POOL_MAX_SETS * data->framesInFlight,
                .poolSizeCount = sizeof(poolSizes) / sizeof(poolSizes[0]),
                .pPoolSizes = poolSizes
            };

            VkResult result;
            if ((result = vkCreateDescriptorPool(renderer->global.device, &descriptorPoolCreateInfo, renderer->global.cpualloc, &newChunk.pool))) {
                return dbc_vkErrToDBCErr(result);
            }

            newChunk.max = descriptorPoolCreateInfo.maxSets;


            ssize_t index = dbc_stableSparseArrayInsert(&data->windowState.descriptorPools, &newChunk);
            if (index < 0) { return ERR_CONTAINER_FAIL; }

            data->windowState.currentPool = index;
            poolChunk = dbc_stableSparseArrayAt(&data->windowState.descriptorPools, data->windowState.currentPool);
        }

        newubo.poolChunkIndex = data->windowState.currentPool;

        VkDescriptorSetAllocateInfo descriptorSetAllocateInfo = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
            .descriptorPool = poolChunk->pool,
            .descriptorSetCount = 1,
            .pSetLayouts = &shader->descriptorLayouts[VK_SHADER_MATERIAL_SET_INDEX]
        };

        vkAllocateDescriptorSets(renderer->global.device, &descriptorSetAllocateInfo, &newubo.set);

        VkDescriptorBufferInfo bufferInfo = {
            .buffer = newubo.gpuBuffer.buffer,
            .offset = 0,
            .range = mat->ubo.size
        };

        VkWriteDescriptorSet descriptorWrite = {
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet = newubo.set,
            .dstBinding = 0,
            .dstArrayElement = 0,
            .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .descriptorCount = 1,
            .pBufferInfo = &bufferInfo
        };

        vkUpdateDescriptorSets(renderer->global.device, 1, &descriptorWrite, 0, NULL);

        if ((code = dbc_bindingSparseArrayInsert(&self->materialFrameUBOS, material, &newubo))) {
            return code;
        }

        frameubo = dbc_bindingSparseArrayAt(&self->materialFrameUBOS, material);

        DBC_ASSERT(frameubo, "Invalid internal state, insertion failed without report somehow");
    }

    if (frameubo->generation != mat->ubo.generation) {
        if ((code = data->util.memToGPUBuffer(data, renderer, &frameubo->gpuBuffer, mat->ubo.data, mat->ubo.size, 0))) {
            return code;
        }

        frameubo->generation = mat->ubo.generation;
    }

    vkCmdBindDescriptorSets(
        self->commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        shader->layout,
        VK_SHADER_MATERIAL_SET_INDEX,
        1,
        &frameubo->set,
        0,
        NULL
    );

    self->currentMaterial = material;
    return ERR_SUCCESS;
}

static const VkFramestateVtable __vkstateVtable = {
    .bindMaterial = __vkframestateBindMaterial
};




static ErrorCode __vkwinCreateSurface(VkWindowData* self) {
    VkResult result = VK_ERROR_INVALID_EXTERNAL_HANDLE; // just an error to ensure failure if one path not implemented

    VkRenderer* renderer = self->renderer;

    if (self->windowState.surface != VK_NULL_HANDLE) { return ERR_SUCCESS; }

    switch(self->parentWindow->backend) {
        #if VK_USE_PLATFORM_XLIB_KHR
        case DBC_WIN_BACKEND_X11:
            //vkCreateXlibSurfaceKHR();
            break;
        #endif

        #if VK_USE_PLATFORM_XCB_KHR
        case DBC_WIN_BACKEND_XCB:
        {
            VkXcbSurfaceCreateInfoKHR createInfo = {
                .sType = VK_STRUCTURE_TYPE_XCB_SURFACE_CREATE_INFO_KHR,
                .connection = xcbenv.conn,
                .window = ((XCBWin*)self->parentWindow)->window
            };

            result = vkCreateXcbSurfaceKHR(renderer->global.instance, &createInfo, renderer->global.cpualloc, &self->windowState.surface);
            break;
        }
        #endif

        #if VK_USE_PLATFORM_WAYLAND_KHR
        case DBC_WIN_BACKEND_WAYLAND:
        {
            VkWaylandSurfaceCreateInfoKHR createInfo = {
                .sType = VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR,
                .display = wlenv.dpy,
                .surface = ((WLWindow*)self->parentWindow)->surf
            };

            result = vkCreateWaylandSurfaceKHR(renderer->global.instance, &createInfo, renderer->global.cpualloc, &self->windowState.surface);
            self->windowState.resizeDebounce = 10000000;
            break;
        }
        #endif

        #if VK_USE_PLATFORM_WIN32_KHR
        case DBC_WIN_BACKEND_WINDOWS:
            //vkCreateWin32SurfaceKHR();
            break;
        #endif

        default:
            return ERR_BAD_ENVIRON;
    }

    return dbc_vkErrToDBCErr(result);
}

static ErrorCode __vkwinCreateSwapchain(VkWindowData* self) {
    VkRenderer* renderer = self->renderer;

    VkPhysicalDeviceInfo* devinfo = &renderer->global.physicalDeviceInfo;

    // Unfortunately, there's no substitute for re-querying the surface formats on each creation.
    // Some platforms really do have the format change for... reasons, and if you don't re-query,
    // you'll have big problems

    VkSurfaceCapabilitiesKHR surfaceCapabilities;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(devinfo->dev, self->windowState.surface, &surfaceCapabilities);

    self->imgCount = surfaceCapabilities.minImageCount + (surfaceCapabilities.minImageCount < 3 ? 1 : 0);
    if (surfaceCapabilities.maxImageCount > 0 && self->imgCount > surfaceCapabilities.maxImageCount) {
        self->imgCount = surfaceCapabilities.maxImageCount;
    }

    uint32_t formatCount;
    vkGetPhysicalDeviceSurfaceFormatsKHR(devinfo->dev, self->windowState.surface, &formatCount, NULL);

    DBC_SCRATCH_PUSH();
    VkSurfaceFormatKHR* surfaceFormats = dbc_alloc(dbc_scratchAllocator(), formatCount * sizeof(VkSurfaceFormatKHR));
    vkGetPhysicalDeviceSurfaceFormatsKHR(devinfo->dev, self->windowState.surface, &formatCount, surfaceFormats);

    bool found = false;
    VkSurfaceFormatKHR chosenFormat = {0};

    for(uint32_t i = 0; i < formatCount; i++) {
        if (surfaceFormats[i].format == VK_FORMAT_B8G8R8A8_SRGB && surfaceFormats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            chosenFormat = surfaceFormats[i];
            found = true;
            break;
        }
    }

    if (!found) {
        chosenFormat = surfaceFormats[0];
    }

    self->windowState.swapExtent = (VkExtent2D){
        .width = CLAMP(self->parentWindow->width, surfaceCapabilities.minImageExtent.width, surfaceCapabilities.maxImageExtent.width),
        .height = CLAMP(self->parentWindow->height, surfaceCapabilities.minImageExtent.height, surfaceCapabilities.maxImageExtent.height),
    };

    VkSwapchainCreateInfoKHR createInfo = {
        .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .surface = self->windowState.surface,
        .minImageCount = self->imgCount,
        .imageColorSpace = chosenFormat.colorSpace,
        .imageExtent = self->windowState.swapExtent,
        .imageFormat = chosenFormat.format,
        .imageArrayLayers = 1,
        .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .preTransform = surfaceCapabilities.currentTransform,
        .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        .presentMode = devinfo->bestSurfacePresentMode,
        .clipped = VK_TRUE,
        .oldSwapchain = VK_NULL_HANDLE
    };

    uint32_t queueFamIndices[] = { devinfo->graphicsFamily, devinfo->presentFamily };
    if (devinfo->graphicsFamily != devinfo->presentFamily) {
        createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        createInfo.queueFamilyIndexCount = 2;
        createInfo.pQueueFamilyIndices = queueFamIndices;
    }
    else {
        createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }

    VkResult result = vkCreateSwapchainKHR(renderer->global.device, &createInfo, renderer->global.cpualloc, &self->windowState.swapChain);

    DBC_SCRATCH_POP();
    return dbc_vkErrToDBCErr(result);
}

static ErrorCode __vkwinCreatePoolsAndBuffers(VkWindowData* self) {
    VkResult result;
    ErrorCode code;

    VkRenderer* renderer = self->renderer;

    VkCommandPoolCreateInfo createInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
        .queueFamilyIndex = renderer->global.physicalDeviceInfo.graphicsFamily
    };

    if ((result = vkCreateCommandPool(renderer->global.device, &createInfo, renderer->global.cpualloc, &self->windowState.cmdPool))) {
        return dbc_vkErrToDBCErr(result);
    }

    VkCommandBufferAllocateInfo commandBufferInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = self->windowState.cmdPool,
        .level =  VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1
    };

    if ((result = vkAllocateCommandBuffers(renderer->global.device, &commandBufferInfo, &self->windowState.transferCmdBuffer))) {
        return dbc_vkErrToDBCErr(result);
    }

    VkAllocCreateInfo allocCreateInfo = {
        .location = VK_MEMORY_LOCATION_HOST,
        .buffer = {
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = VK_WINDOW_TRANSFERBUF_BASE_SIZE,
            .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        }
    };

    if ((code = renderer->gpuAllocator->allocBuffer(renderer->gpuAllocator, &allocCreateInfo, &self->windowState.transferBuffer))) {
        return code;
    }

    VkDescriptorPoolChunk newChunk = {0};

    VkDescriptorPoolSize poolSizes[] = {
        {
            .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .descriptorCount = VK_DESCRIPTOR_POOL_MAX_SETS * self->framesInFlight
        },
        {
            .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .descriptorCount = VK_DESCRIPTOR_POOL_MAX_SETS * self->framesInFlight * DBC_MAX_MATERIAL_TEXTURES
        }
    };

    VkDescriptorPoolCreateInfo descriptorPoolCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets = VK_DESCRIPTOR_POOL_MAX_SETS * self->framesInFlight,
        .poolSizeCount = sizeof(poolSizes) / sizeof(poolSizes[0]),
        .pPoolSizes = poolSizes
    };

    if ((result = vkCreateDescriptorPool(renderer->global.device, &descriptorPoolCreateInfo, renderer->global.cpualloc, &newChunk.pool))) {
        return dbc_vkErrToDBCErr(result);
    }

    newChunk.max = descriptorPoolCreateInfo.maxSets;

    self->windowState.descriptorPools = dbc_stableSparseArrayInit(VkDescriptorPoolChunk, self->allocator);

    ssize_t index = dbc_stableSparseArrayInsert(&self->windowState.descriptorPools, &newChunk);
    if (index < 0) { return ERR_CONTAINER_FAIL; }

    self->windowState.currentPool = index;

    return ERR_SUCCESS;
}

static ErrorCode __vkwinCreateFramebuffers(VkWindowData* self) {
    if (self->windowState.swapChain == VK_NULL_HANDLE) {
        return ERR_INVALID_STATE;
    }

    ErrorCode code;
    VkResult result;

    VkRenderer* renderer = self->renderer;

    uint32_t realImgCount;
    vkGetSwapchainImagesKHR(renderer->global.device, self->windowState.swapChain, &realImgCount, NULL);

    self->imgCount = realImgCount;

    if (!((self->framebuffers = dbc_alloc(self->allocator, self->imgCount * sizeof(VkCompositeFramebuffer))))) {
        return ERR_ALLOC_FAIL;
    }

    memset(self->framebuffers, 0, self->imgCount * sizeof(VkCompositeFramebuffer));

    DBC_SCRATCH_PUSH();
    VkImage* swapImages;
    if (!((swapImages = dbc_alloc(dbc_scratchAllocator(), self->imgCount * sizeof(*swapImages))))) {
        code = ERR_ALLOC_FAIL;
        goto fail;
    }

    vkGetSwapchainImagesKHR(renderer->global.device, self->windowState.swapChain, &realImgCount, swapImages);

    for(size_t i = 0; i < self->imgCount; i++) {
        VkCompositeFramebuffer* fb = &self->framebuffers[i];

        fb->attachments[VK_FRAMEBUFFER_COLOR_INDEX] = swapImages[i];

        VkImageViewCreateInfo viewCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image = fb->attachments[VK_FRAMEBUFFER_COLOR_INDEX],
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = renderer->global.physicalDeviceInfo.bestSurfaceFormat.format,
            .components = {
                .r = VK_COMPONENT_SWIZZLE_IDENTITY,
                .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                .a = VK_COMPONENT_SWIZZLE_IDENTITY,
            },
            .subresourceRange = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1
            }
        };

        if ((result = vkCreateImageView(renderer->global.device, &viewCreateInfo, renderer->global.cpualloc, &fb->views[VK_FRAMEBUFFER_COLOR_INDEX])) != VK_SUCCESS) {
            code = dbc_vkErrToDBCErr(result);
            goto fail;
        }

        // If we're doing dynamic rendering, we don't need an
        // actual framebuffer
        if (VK_OPT_EXT_DYNAMIC_RENDER_SUPPORTED) {
            continue;
        }

        dbc_logWrite(renderer->vklog, DBC_LOGLEVEL_ERROR, "Dynamic rendering not enabled, framebuffer creation not implemented in this case");
        code = ERR_NOT_IMPLEMENTED;
        goto fail;

        // TODO: handle proper framebuffers + renderpasses
        VkFramebufferCreateInfo fbCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
            // TODO: Need a bunch of info, most is simple, renderpass will be tricky
        };

        if ((result = vkCreateFramebuffer(renderer->global.device, &fbCreateInfo, renderer->global.cpualloc, &fb->framebuffer))) {
            return dbc_vkErrToDBCErr(result);
        }
    }

    DBC_SCRATCH_POP();
    return ERR_SUCCESS;
fail:
    DBC_SCRATCH_POP();
    return code;
}

static ErrorCode __vkwinCreateFramestates(VkWindowData* self) {
    if (self->windowState.cmdPool == VK_NULL_HANDLE) {
        return ERR_INVALID_STATE;
    }

    VkRenderer* renderer = self->renderer;

    VkResult result;

    if (!((self->frameStates = dbc_alloc(self->allocator, self->imgCount * sizeof(VkFrameState))))) {
        return ERR_ALLOC_FAIL;
    }

    memset(self->frameStates, 0, self->imgCount * sizeof(VkFrameState));

    VkCommandBufferAllocateInfo commandBufferInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = self->windowState.cmdPool,
        .level =  VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = self->imgCount
    };

    DBC_SCRATCH_PUSH();
    VkCommandBuffer* buffers = dbc_alloc(dbc_scratchAllocator(), self->imgCount * sizeof(VkCommandBuffer));
    if ((result = vkAllocateCommandBuffers(renderer->global.device, &commandBufferInfo, buffers))) {
        DBC_SCRATCH_POP();
        return dbc_vkErrToDBCErr(result);
    }

    for(size_t i = 0; i < self->imgCount; i++) {
        VkFrameState* fs = &self->frameStates[i];
        fs->commandBuffer = buffers[i];

        fs->materialFrameUBOS = dbc_bindingSparseArrayInit(VkGPUMaterialFrameUBO, self->allocator);
        fs->vtable = __vkstateVtable;
    }

    DBC_SCRATCH_POP();
    return ERR_SUCCESS;
}

static ErrorCode __vkwinCreateSyncPrimitives(VkWindowData* self) {
    ErrorCode code;
    size_t i = 0;

    DBCAllocator* a = self->allocator;
    VkRenderer* renderer = self->renderer;

    self->windowSync.inFlightFences = dbc_alloc(a, self->framesInFlight * sizeof(VkFence));
    if (!self->windowSync.inFlightFences) { code = ERR_ALLOC_FAIL; goto fail; }

    self->windowSync.imgAvailSems = dbc_alloc(a, self->framesInFlight * sizeof(VkSemaphore));
    if (!self->windowSync.imgAvailSems) { code = ERR_ALLOC_FAIL; goto fail; }

    self->windowSync.imgFinishedSems = dbc_alloc(a, self->framesInFlight * sizeof(VkSemaphore));
    if (!self->windowSync.imgFinishedSems) { code = ERR_ALLOC_FAIL; goto fail; }

    memset(self->windowSync.inFlightFences, 0, self->framesInFlight * sizeof(VkFence));
    memset(self->windowSync.imgAvailSems, 0, self->framesInFlight * sizeof(VkSemaphore));
    memset(self->windowSync.imgFinishedSems, 0, self->framesInFlight * sizeof(VkSemaphore));

    for(; i < self->framesInFlight; i++) {
        VkFenceCreateInfo fenceInfo = {
            .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
            .flags = VK_FENCE_CREATE_SIGNALED_BIT
        };

        VkSemaphoreCreateInfo semInfo = { .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };

        if (
            vkCreateSemaphore(renderer->global.device, &semInfo, renderer->global.cpualloc, &self->windowSync.imgAvailSems[i]) != VK_SUCCESS ||
            vkCreateSemaphore(renderer->global.device, &semInfo, renderer->global.cpualloc, &self->windowSync.imgFinishedSems[i]) != VK_SUCCESS ||
            vkCreateFence(renderer->global.device, &fenceInfo, renderer->global.cpualloc, &self->windowSync.inFlightFences[i])
        ) {
            code = ERR_LIBRARY_CALL_FAIL;
            goto fail;
        }
    }

    return ERR_SUCCESS;

fail:
    if (self->windowSync.inFlightFences) {
        for(size_t j = 0; j < i; j++) { vkDestroyFence(renderer->global.device, self->windowSync.inFlightFences[j], renderer->global.cpualloc); }

        dbc_free(a, self->windowSync.inFlightFences);
    }

    if (self->windowSync.imgAvailSems) {
        for(size_t j = 0; j < i; j++) { vkDestroySemaphore(renderer->global.device, self->windowSync.imgAvailSems[j], renderer->global.cpualloc); }
        dbc_free(a, self->windowSync.imgAvailSems);
    }

    if (self->windowSync.imgFinishedSems) {
        for(size_t j = 0; j < i; j++) { vkDestroySemaphore(renderer->global.device, self->windowSync.imgFinishedSems[j], renderer->global.cpualloc); }
        dbc_free(a, self->windowSync.imgFinishedSems);
    }

    return code;
}

static void __vkwinDestroySurface(VkWindowData* self) {
    VkRenderer* renderer = self->renderer;

    if (self->windowState.surface != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(renderer->global.instance, self->windowState.surface, renderer->global.cpualloc);
        self->windowState.surface = VK_NULL_HANDLE;
    }
}

static void __vkwinDestroySwapchain(VkWindowData* self) {
    VkRenderer* renderer = self->renderer;

    if (self->windowState.swapChain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(renderer->global.device, self->windowState.swapChain, renderer->global.cpualloc);
        self->windowState.swapChain = VK_NULL_HANDLE;
    }
}

static void __vkwinDestroyPoolsAndBuffers(VkWindowData* self) {
    VkRenderer* renderer = self->renderer;

    if (self->windowState.transferBuffer.buffer != VK_NULL_HANDLE) {
        renderer->gpuAllocator->freeBuffer(renderer->gpuAllocator, &self->windowState.transferBuffer);
        memset(&self->windowState.transferBuffer, 0, sizeof(self->windowState.transferBuffer));
    }

    if (self->windowState.cmdPool != VK_NULL_HANDLE) {
        vkDestroyCommandPool(renderer->global.device, self->windowState.cmdPool, renderer->global.cpualloc);
        self->windowState.cmdPool = VK_NULL_HANDLE;
        self->windowState.transferCmdBuffer = VK_NULL_HANDLE;
    }

    foreach(VkDescriptorPoolChunk*, chunk, &self->windowState.descriptorPools) {
        vkDestroyDescriptorPool(renderer->global.device, chunk->pool, renderer->global.cpualloc);
    }

    dbc_stableSparseArrayDeinit(&self->windowState.descriptorPools);
}

static void __vkwinDestroyFramebuffers(VkWindowData* self) {
    VkRenderer* renderer = self->renderer;

    if (self->framebuffers) {

        for(size_t i = 0; i < self->imgCount; i++) {
            VkCompositeFramebuffer* fb = &self->framebuffers[i];

            if (fb->framebuffer != VK_NULL_HANDLE) {
                vkDestroyFramebuffer(renderer->global.device, fb->framebuffer, renderer->global.cpualloc);
                fb->framebuffer = VK_NULL_HANDLE;
            }

            for(size_t j = 0; j < sizeof(fb->views) / sizeof(fb->views[0]); j++) {
                vkDestroyImageView(renderer->global.device, fb->views[j], renderer->global.cpualloc);
            }

            // TODO: when other attachments besides the color are implemented, they'll need cleanup
        }

        dbc_free(self->allocator, self->framebuffers);
        self->framebuffers = NULL;
    }
}

static void __vkwinDestroyFramestates(VkWindowData* self) {
    VkRenderer* renderer = self->renderer;

    if (self->frameStates) {

        for(size_t i = 0; i < self->imgCount; i++) {
            VkFrameState* fs = &self->frameStates[i];

            foreach(VkGPUMaterialFrameUBO*, ubo, &fs->materialFrameUBOS) {
                renderer->gpuAllocator->freeBuffer(renderer->gpuAllocator, &ubo->gpuBuffer);
            }

            dbc_bindingSparseArrayDeinit(&fs->materialFrameUBOS);
        }

        dbc_free(self->allocator, self->frameStates);
        self->frameStates = NULL;
    }
}

static void __vkwinDestroySyncPrimitives(VkWindowData* self) {
    VkRenderer* renderer = self->renderer;

    DBCAllocator* a = self->allocator;

    if (self->windowSync.inFlightFences) {
        for(size_t j = 0; j < self->framesInFlight; j++) { vkDestroyFence(renderer->global.device, self->windowSync.inFlightFences[j], renderer->global.cpualloc); }

        dbc_free(a, self->windowSync.inFlightFences);
        self->windowSync.inFlightFences = NULL;
    }

    if (self->windowSync.imgAvailSems) {
        for(size_t j = 0; j < self->framesInFlight; j++) { vkDestroySemaphore(renderer->global.device, self->windowSync.imgAvailSems[j], renderer->global.cpualloc); }

        dbc_free(a, self->windowSync.imgAvailSems);
        self->windowSync.imgAvailSems = NULL;
    }

    if (self->windowSync.imgFinishedSems) {
        for(size_t j = 0; j < self->framesInFlight; j++) { vkDestroySemaphore(renderer->global.device, self->windowSync.imgFinishedSems[j], renderer->global.cpualloc); }

        dbc_free(a, self->windowSync.imgFinishedSems);
        self->windowSync.imgFinishedSems = NULL;
    }
}


static ErrorCode __vkwinRecreateSwapchain(VkWindowData* self, bool force) {
    ErrorCode code;

    if (!force) {
        if (self->windowState.lastResize != 0) {
            if (dbc_timestamp() - self->windowState.lastResize < self->windowState.resizeDebounce) { return ERR_SUCCESS; }
        }

        self->windowState.lastResize = dbc_timestamp();
    }

    if ((code = self->stateManagement.waitInactive(self))) { return code; }



    self->stateManagement.destroyFrameBuffers(self);
    self->stateManagement.destroySwapchain(self);

    if ((code = self->stateManagement.createSwapchain(self))) { return code; }
    if ((code = self->stateManagement.createFrameBufffers(self))) { return code; }

    self->currentFrame = 0;

    dbc_mat4Ortho(0.0f, (float)self->parentWindow->width, (float)self->parentWindow->height, 0.0f, 0.0f, 1.0f, self->windowState.ortho);
    self->windowState.orthoGeneration++;

    return ERR_SUCCESS;
}

static ErrorCode __vkwinWaitInactive(VkWindowData* self) {
    uint64_t wait = 1000000000; // 1 sec in ns
    return dbc_vkErrToDBCErr(vkWaitForFences(self->renderer->global.device, self->framesInFlight , self->windowSync.inFlightFences, VK_TRUE, wait));
}

static void __vkwinDeinit(VkWindowData* self) {
    DBCAllocator* a = self->allocator;
    memset(self, 0, sizeof(*self));
    dbc_free(a, self);
}


static const struct VkWindowStateVtable __vkwinStateMethods = {
    .createSurface = __vkwinCreateSurface,
    .createSwapchain =  __vkwinCreateSwapchain,
    .createPoolsAndBuffers = __vkwinCreatePoolsAndBuffers,
    .createFrameBufffers = __vkwinCreateFramebuffers,
    .createFrameStates = __vkwinCreateFramestates,
    .createSyncPrimitives = __vkwinCreateSyncPrimitives,

    .destroySurface = __vkwinDestroySurface,
    .destroySwapchain = __vkwinDestroySwapchain,
    .destroyPoolsAndBuffers = __vkwinDestroyPoolsAndBuffers,
    .destroyFrameBuffers = __vkwinDestroyFramebuffers,
    .destroyFrameStates = __vkwinDestroyFramestates,
    .destroySyncPrimitives = __vkwinDestroySyncPrimitives,

    .recreateSwapchain = __vkwinRecreateSwapchain,
    .waitInactive = __vkwinWaitInactive,

    .deinit = __vkwinDeinit
};


/** Handles transitioning the framebuffer to the needed layout for the next render operations. Exclusively
 * used when doing dynamic rendering, as regular render passes do this automatically.
 *
 * @param self self
 * @param format The format to transition to
 * @param attachments Which attachments to transition
 * @return ERR_INVALID_STATE - if an unrecognized attachment is requested
 * @return ERR_SUCCESS
 */
static ErrorCode __vkwinTransitionFramebufferFormat(VkWindowData* self, VkFramebufferFormat format, DBCWindowAttachments attachments) {
    PARAM_CHECK(attachments != DBC_WINATTACHENT_NONE, return ERR_ILLEGAL_PARAMS; );

    VkImageMemoryBarrier barriers[VK_FRAMEBUFFER_ATTACHMENTS];
    uint32_t barrierCount = 0;

    VkCompositeFramebuffer* fb = &self->framebuffers[self->imgIndex];
    for(uint32_t i = 0; i < VK_FRAMEBUFFER_ATTACHMENTS; i++) {
        uint32_t index = (1 << i);

        if (attachments & index) {
            VkImageLayout initialLayout;
            VkImageLayout targetLayout;
            VkAccessFlags accessFlags;
            VkImageAspectFlagBits imageAspectFlagBits;

            switch(fb->format[i]) {
                case VK_FRAMEBUFFER_FORMAT_UNDEFINED: initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; break;
                case VK_FRAMEBUFFER_FORMAT_PRESENT: initialLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR; break;
                case VK_FRAMEBUFFER_FORMAT_ATTACHMENT_OPTIMAL:
                    switch(i) {
                        case VK_FRAMEBUFFER_COLOR_INDEX: initialLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; break;
                        case VK_FRAMEBUFFER_DEPTH_INDEX: initialLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; break;
                        case VK_FRAMEBUFFER_STENCIL_INDEX: initialLayout = VK_IMAGE_LAYOUT_STENCIL_ATTACHMENT_OPTIMAL; break;
                        default: return ERR_INVALID_STATE;
                    }
                    break;
                default: return ERR_INVALID_STATE;
            }

            switch(format) {
                case VK_FRAMEBUFFER_FORMAT_UNDEFINED: targetLayout = VK_IMAGE_LAYOUT_UNDEFINED; break;
                case VK_FRAMEBUFFER_FORMAT_PRESENT: targetLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR; break;
                case VK_FRAMEBUFFER_FORMAT_ATTACHMENT_OPTIMAL:
                    switch(i) {
                        case VK_FRAMEBUFFER_COLOR_INDEX: targetLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; break;
                        case VK_FRAMEBUFFER_DEPTH_INDEX: targetLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; break;
                        case VK_FRAMEBUFFER_STENCIL_INDEX: targetLayout = VK_IMAGE_LAYOUT_STENCIL_ATTACHMENT_OPTIMAL; break;
                        default: return ERR_INVALID_STATE;
                    }
                    break;
                default: return ERR_INVALID_STATE;
            }

            // No transition required if they're already in that format
            if (initialLayout == targetLayout) {
                continue;
            }

            switch(i) {
                case VK_FRAMEBUFFER_COLOR_INDEX:
                    accessFlags = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
                    imageAspectFlagBits = VK_IMAGE_ASPECT_COLOR_BIT;
                    break;
                case VK_FRAMEBUFFER_DEPTH_INDEX:
                    accessFlags = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
                    imageAspectFlagBits = VK_IMAGE_ASPECT_DEPTH_BIT;
                    break;
                case VK_FRAMEBUFFER_STENCIL_INDEX:
                    accessFlags = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
                    imageAspectFlagBits = VK_IMAGE_ASPECT_STENCIL_BIT;
                    break;
                default: return ERR_INVALID_STATE;
            }



            barriers[i] = (VkImageMemoryBarrier){
                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
                .oldLayout = initialLayout,
                .newLayout = targetLayout,
                .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                .image = fb->attachments[i],
                .subresourceRange = {
                    .aspectMask = imageAspectFlagBits,
                    .levelCount = 1,
                    .layerCount = 1
                },
                .dstAccessMask = accessFlags
            };

            switch(targetLayout) {
                case VK_IMAGE_LAYOUT_UNDEFINED: fb->format[i] = VK_FRAMEBUFFER_FORMAT_UNDEFINED; break;
                case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR: fb->format[i] = VK_FRAMEBUFFER_FORMAT_PRESENT; break;
                case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:
                case VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL:
                case VK_IMAGE_LAYOUT_STENCIL_ATTACHMENT_OPTIMAL:
                    fb->format[i] = VK_FRAMEBUFFER_FORMAT_ATTACHMENT_OPTIMAL;
                    break;
                default:
                    return ERR_INVALID_STATE;
            }

            barrierCount++;
        }
    }

    VkCommandBuffer cmdbuffer = self->frameStates[self->imgIndex].commandBuffer;


    VkPipelineStageFlags srcStageFlags = 0;
    VkPipelineStageFlags dstStageFlags = 0;

    if (attachments & DBC_WINATTACHMENT_COLOR) {
        srcStageFlags |= VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        dstStageFlags |= VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    }

    if (attachments & DBC_WINATTACHMENT_DEPTH || attachments & DBC_WINATTACHMENT_STENCIL) {
        srcStageFlags |= VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
        dstStageFlags |= VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    }

    if (format == VK_FRAMEBUFFER_FORMAT_PRESENT) {
        dstStageFlags |= VK_PIPELINE_STAGE_TRANSFER_BIT;
    }

    vkCmdPipelineBarrier(
        cmdbuffer,
        srcStageFlags,
        dstStageFlags,
        0,
        0, NULL,
        0, NULL,
        barrierCount, barriers
    );

    return ERR_SUCCESS;
}

static ErrorCode __vkwinNextFrame(VkWindowData* self, VkRenderer* renderer) {
    VkResult result;
    ErrorCode code;
retry:

    vkWaitForFences(renderer->global.device, 1, &self->windowSync.inFlightFences[self->currentFrame], VK_TRUE, UINT64_MAX);

    if ((result = vkAcquireNextImageKHR(renderer->global.device, self->windowState.swapChain, UINT64_MAX, self->windowSync.imgAvailSems[self->currentFrame], VK_NULL_HANDLE, &self->imgIndex)) != VK_SUCCESS) {
        if (result == VK_SUBOPTIMAL_KHR) {
            if ((code = self->stateManagement.recreateSwapchain(self, true))) {
                return code;
            }

            goto retry;
        }

        return dbc_vkErrToDBCErr(result);
    }

    vkResetFences(renderer->global.device, 1, &self->windowSync.inFlightFences[self->currentFrame]);

    VkCommandBufferBeginInfo beginInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO
    };

    VkFrameState* fs = self->frameManagement.currentFrameState(self);

    fs->currentPass = DBC_WINATTACHENT_NONE;
    fs->currentMesh = DBC_INVALID_RESOURCE;
    fs->currentMaterial = DBC_INVALID_RESOURCE;
    fs->currentShader = DBC_INVALID_RESOURCE;

    vkResetCommandBuffer(fs->commandBuffer, 0);
    if ((result = vkBeginCommandBuffer(fs->commandBuffer, &beginInfo)) != VK_SUCCESS) {
        return dbc_vkErrToDBCErr(result);
    }

    if (VK_OPT_EXT_DYNAMIC_RENDER_SUPPORTED) {
        ErrorCode code;
        if ((code = __vkwinTransitionFramebufferFormat(self, VK_FRAMEBUFFER_FORMAT_ATTACHMENT_OPTIMAL, self->windowState.attachments))) {
            return code;
        }
    }

    return ERR_SUCCESS;
}

static VkFrameState* __vkwinCurrentFrameState(VkWindowData* self) {
    return &self->frameStates[self->imgIndex];
}

static VkCompositeFramebuffer* __vkwinCurrentFramebuffer(VkWindowData* self) {
    return &self->framebuffers[self->imgIndex];
}

static ErrorCode __vkwinPresentFrame(VkWindowData* self, VkRenderer* renderer) {
    VkResult result;
    ErrorCode code;

    VkFrameState* fs = self->frameManagement.currentFrameState(self);

    if (VK_OPT_EXT_DYNAMIC_RENDER_SUPPORTED) {
        if ((code = __vkwinTransitionFramebufferFormat(self, VK_FRAMEBUFFER_FORMAT_PRESENT, self->windowState.attachments))) {
            return code;
        }
    }

    VkCommandBuffer cmdbuf = fs->commandBuffer;
    VkSemaphore waitSemaphores[] = { self->windowSync.imgAvailSems[self->currentFrame] };
    VkSemaphore signalSemaphores[] = { self->windowSync.imgFinishedSems[self->currentFrame] };

    vkEndCommandBuffer(cmdbuf);

    VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };
    VkSubmitInfo submitInfo = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .waitSemaphoreCount = sizeof(waitSemaphores) / sizeof(waitSemaphores[0]),
        .pWaitSemaphores = waitSemaphores,
        .pWaitDstStageMask = waitStages,
        .commandBufferCount = 1,
        .pCommandBuffers = &cmdbuf,
        .signalSemaphoreCount = sizeof(signalSemaphores) / sizeof(signalSemaphores[0]),
        .pSignalSemaphores = signalSemaphores
    };

    if ((result = vkQueueSubmit(renderer->global.graphicsQueue, 1, &submitInfo, self->windowSync.inFlightFences[self->currentFrame])) != VK_SUCCESS) {
        return dbc_vkErrToDBCErr(result);
    }

    VkPresentInfoKHR presentInfo = {
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .waitSemaphoreCount = sizeof(signalSemaphores) / sizeof(signalSemaphores[0]),
        .pWaitSemaphores = signalSemaphores,
        .swapchainCount = 1,
        .pSwapchains = &self->windowState.swapChain,
        .pImageIndices = &self->imgIndex
    };

    if ((result = vkQueuePresentKHR(renderer->global.presentFamily, &presentInfo) != VK_SUCCESS)) {
        return dbc_vkErrToDBCErr(result);
    }

    self->currentFrame = (self->currentFrame + 1) % self->framesInFlight;

    return ERR_SUCCESS;
}

static const struct VkWindowFrameVtable __vkwinFrameMethods = {
    .nextFrame = __vkwinNextFrame,
    .currentFrameState = __vkwinCurrentFrameState,
    .currentFrameBuffer = __vkwinCurrentFramebuffer,
    .presentCurrentFrame = __vkwinPresentFrame
};

static ErrorCode __vkwinEnsureTransferBufferSize(VkWindowData* self, VkRenderer* renderer, size_t size) {
    if (size <= self->windowState.transferBuffer.allocation.size) { return ERR_SUCCESS; }

    VkAllocCreateInfo allocCreateInfo = {
        .location = VK_MEMORY_LOCATION_HOST,
        .buffer = {
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
            .size = size
        }
    };

    return renderer->gpuAllocator->reallocBuffer(renderer->gpuAllocator, &allocCreateInfo, &self->windowState.transferBuffer);
}

static ErrorCode __vkwinMemToGPUBuffer(VkWindowData* self, VkRenderer* renderer, VkAllocBuffer* buffer, const void* data, size_t size, size_t offset) {
    PARAM_CHECK(data && size > 0 && offset < buffer->allocation.size && (buffer->allocation.size - offset) >= size, return ERR_ILLEGAL_PARAMS; );

    ErrorCode code;
    VkResult result;

    if ((code = self->util.ensureTransferBufferSize(self, renderer, size))) {
        return code;
    }

    void* mapping;
    if ((result = vkMapMemory(renderer->global.device, self->windowState.transferBuffer.allocation.deviceMemory, self->windowState.transferBuffer.allocation.offset, size, 0, &mapping))) {
        return dbc_vkErrToDBCErr(result);
    }

    memcpy(mapping, data, size);
    vkUnmapMemory(renderer->global.device, self->windowState.transferBuffer.allocation.deviceMemory);

    VkCommandBufferBeginInfo beginInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
    };

    if ((result = vkBeginCommandBuffer(self->windowState.transferCmdBuffer, &beginInfo)) != VK_SUCCESS) {
        return dbc_vkErrToDBCErr(result);
    }

    VkBufferCopy copyRegion = {
        .size = size,
        .srcOffset = 0,
        .dstOffset = offset
    };

    vkCmdCopyBuffer(self->windowState.transferCmdBuffer, self->windowState.transferBuffer.buffer, buffer->buffer, 1, &copyRegion);
    vkEndCommandBuffer(self->windowState.transferCmdBuffer);

    VkSubmitInfo submitInfo = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .commandBufferCount = 1,
        .pCommandBuffers = &self->windowState.transferCmdBuffer
    };

    // TODO: at some point, make this a fence instead
    vkQueueSubmit(renderer->global.graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(renderer->global.graphicsQueue);

    return ERR_SUCCESS;
}


static const struct VkWindowUtilVtable __vkwinUtilMethods = {
    .ensureTransferBufferSize = __vkwinEnsureTransferBufferSize,
    .memToGPUBuffer = __vkwinMemToGPUBuffer,
};

VkWindowData* dbc_vkWindowDataInit(DBCOptWindow* window, uint32_t framesInFlight, DBCWindowAttachments attachments) {
    DBCAllocator* a = window->allocator;
    VkWindowData* data = dbc_alloc(a, sizeof(VkWindowData));
    if (!data) { return NULL; }

    memset(data, 0, sizeof(*data));

    data->allocator = a;
    data->parentWindow = window;
    data->framesInFlight = framesInFlight;
    data->stateManagement = __vkwinStateMethods;
    data->frameManagement = __vkwinFrameMethods;
    data->util = __vkwinUtilMethods;

    data->windowState.attachments = attachments;

    dbc_mat4Ortho(0.0f, (float)window->width, (float)window->height, 0.0f, 0.0f, 1.0f, data->windowState.ortho);
    data->windowState.orthoGeneration = 1;

    return data;
}
