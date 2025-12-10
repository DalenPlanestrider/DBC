#include "dbc/render/vulkan/l2_window.h"
#include "dbc/render/vulkan/l1_base.h"


CPPGUARD

#if VK_USE_PLATFORM_WAYLAND_KHR 
#include "dbc/platform/linux/wayland/wayland.h"

static ErrorCode __dbc_vkWindowWaylandSurfaceInit(DBCVulkanRenderer* vk, DBCOptWindow* window) {
    VkWaylandSurfaceCreateInfoKHR createInfo = {
        .sType = VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR,
        .display = wlenv.dpy,
        .surface = ((WLWindow*)window)->surf
    };

    VkWindowScope* vkwin = (VkWindowScope*)window->scope;
    VkResult result;

    if ((result = vkCreateWaylandSurfaceKHR(vk->instance, &createInfo, vk->vkCPUAlloc, &vkwin->surface)) != VK_SUCCESS) {
        VK_ERROR("Failed to create wayland surface: {vkresult}", result);
        return ERR_SYSCALL_FAIL;
    }

    return ERR_SUCCESS;

}
#endif

#if VK_USE_PLATFORM_XCB_KHR
#include "dbc/platform/linux/xcb.h"

static ErrorCode __dbc_vkWindowXCBSurfaceInit(DBCVulkanRenderer* vk, DBCOptWindow* window) {
    XCBWin* win = (XCBWin*)window;

    VkXcbSurfaceCreateInfoKHR createInfo = {
        .sType = VK_STRUCTURE_TYPE_XCB_SURFACE_CREATE_INFO_KHR,
        .connection = xcb.conn,
        .window = win->window
    };

    VkWindowScope* scope = window->scope;

    if (vkCreateXcbSurfaceKHR(vk->instance, &createInfo, NULL, &scope->surface) != VK_SUCCESS) {
        DBC_ERROR("Failed to create WB_XCB surface");
        return ERR_SYSCALL_FAIL;
    }

    return ERR_SUCCESS;
}
#endif

#if VK_USE_PLATFORM_WIN32_KHR
static ErrorCode __dbc_vkWindowWin32SurfaceInit(DBCVulkanRenderer* vk, DBCOptWindow* window) {
    return ERR_NOT_IMPLEMENTED;
}
#endif

ErrorCode dbc_vkWindowSurfaceInit(DBCVulkanRenderer* vk, DBCOptWindow* window) {
    if (window->scope) {
        VkWindowScope* vkwindow = window->scope;
        if (vkwindow->surface != VK_NULL_HANDLE) {
            return ERR_ALREADY_INIT;
        }
    }

    DBCAllocator* a = window->allocator ? window->allocator : vk->pAlloc;

    VkWindowScope* vkwindow = dbc_alloc(a, sizeof(VkWindowScope));
    if (!vkwindow) {
        return ERR_ALLOC_FAIL;
    }

    memset(vkwindow, 0, sizeof(*vkwindow));

    vkwindow->alloc = a;
    vkwindow->renderer = vk;

    window->scope = vkwindow;

    ErrorCode code;

    switch(window->backend) {
        #if VK_USE_PLATFORM_WAYLAND_KHR 
        case DBC_WIN_BACKEND_WAYLAND:
            code = __dbc_vkWindowWaylandSurfaceInit(vk, window);
            break;
        #endif

        #if VK_USE_PLATFORM_XCB_KHR
        case DBC_WIN_BACKEND_XCB:
            code = __dbc_vkWindowXCBSurfaceInit(vk, window);
            break;
        #endif

        #if VK_USE_PLATFORM_WIN32_KHR
        case DBC_WIN_BACKEND_WINDOWS:
            code = __dbc_vkWindowWin32SurfaceInit(vk, window);
            break;
        #endif

        default:
            code = ERR_BAD_ENVIRON;
            break;
    }

    if (code != ERR_SUCCESS) {
        VK_ERROR("Window layer failed to create surface with code: {code}", code);
        dbc_free(window->allocator, vkwindow);
        window->scope = NULL;
        return code;
    }

    vk->windowCount++;

    return ERR_SUCCESS;
}


ssize_t dbc_vkWindowExtensions(DBCOptWindow* window, const char** nullable extensionsOut) {
    switch (window->backend) {
        #if VK_USE_PLATFORM_WAYLAND_KHR
        case DBC_WIN_BACKEND_WAYLAND:
            if (extensionsOut) {
                *extensionsOut = VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME;
            }

            return 1;
        #endif

        #if VK_USE_PLATFORM_XCB_KHR
        case DBC_WIN_BACKEND_XCB:
            if (extensionsOut) {
                *extensionsOut = VK_KHR_XCB_SURFACE_EXTENSION_NAME;
            }

            return 1;
        #endif

        #if VK_USE_PLATFORM_XLIB_KHR
        case DBC_WIN_BACKEND_X11:
            if (extensionsOut) {
                *extensionsOut = VK_KHR_XLIB_SURFACE_EXTENSION_NAME;
            }

            return 1;
        #endif

        #if VK_USE_PLATFORM_WIN32_KHR
        case DBC_WIN_BACKEND_WINDOWS:
            if (extensionsOut) {
                *extensionsOut = VK_KHR_WIN32_SURFACE_EXTENSION_NAME;
            }

            return 1;
        #endif

        default: return -1;
    }
}

void dbc_vkWindowSurfaceDeinit(DBCVulkanRenderer* vk, DBCOptWindow* window) {
    VkWindowScope* vkwindow = window->scope;

    dbc_vkSwapSupportDetailsDeinit(vkwindow->swapSupportDetails);

    vkDestroySurfaceKHR(vk->instance, vkwindow->surface, vk->vkCPUAlloc);

    dbc_free(vkwindow->alloc, window->scope);
    window->scope = NULL;

    vk->windowCount--;
}

ErrorCode dbc_vkWindowSwapchainInit(DBCVulkanRenderer* vk, DBCOptWindow* window) {
    VkWindowScope* vkwin = NULL;

    if (window && window->scope) {
        vkwin = window->scope;

        if (!vkwin->swapSupportDetails) {
            return ERR_LOGIC_TRAP;
        }

        if (vkwin->swapchain != VK_NULL_HANDLE) {
            return ERR_ALREADY_INIT;
        }
    }
    else {
        return ERR_LOGIC_TRAP;
    }

    vkwin->swapFormat = vkwin->swapSupportDetails->formats[0];

    for(size_t i = 0; i < vkwin->swapSupportDetails->formatCount; i++) {
        if (
            vkwin->swapSupportDetails->formats[i].format == VK_FORMAT_B8G8R8_SRGB &&
            vkwin->swapSupportDetails->formats[i].colorSpace == VK_COLORSPACE_SRGB_NONLINEAR_KHR
        ) {
            vkwin->swapFormat = vkwin->swapSupportDetails->formats[i];
            break;
        }
    }

    vkwin->swapPresentMode = VK_PRESENT_MODE_FIFO_KHR;

    for(size_t i = 0; i < vkwin->swapSupportDetails->presentModeCount; i++) {
        if (vkwin->swapSupportDetails->presentModes[i] == VK_PRESENT_MODE_MAILBOX_KHR) {
            vkwin->swapPresentMode = VK_PRESENT_MODE_MAILBOX_KHR;
            break;
        }
    }


    VkSurfaceCapabilitiesKHR* curCap = &vkwin->swapSupportDetails->capabilities;
    VkExtent2D curExtent = curCap->currentExtent;

    if (curExtent.width != UINT32_MAX) {
        vkwin->swapExtent = curExtent;
    }
    else {
        vkwin->swapExtent = (VkExtent2D){
            .width = CLAMP(window->width, curCap->minImageExtent.width, curCap->maxImageExtent.width),
            .height = CLAMP(window->height, curCap->minImageExtent.height, curCap->maxImageExtent.height)
        };
    }

    const uint32_t desiredFrames = 2;

    if (curCap->maxImageCount == 0) {
        vkwin->swapImageCount = MAX(curCap->minImageCount, desiredFrames);
    }
    else {
        vkwin->swapImageCount = CLAMP(desiredFrames, curCap->minImageCount, curCap->maxImageCount);
    }

    vkwin->maxFrames = desiredFrames;

    VkSwapchainCreateInfoKHR swapCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .surface = vkwin->surface,
        .minImageCount = vkwin->swapImageCount,
        .imageColorSpace = vkwin->swapFormat.colorSpace,
        .imageExtent = vkwin->swapExtent,
        .imageArrayLayers = 1,
        .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .imageFormat = vkwin->swapFormat.format,
        .preTransform = curCap->currentTransform,
        .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        .presentMode = vkwin->swapPresentMode,
        .clipped = VK_TRUE,
        .oldSwapchain = VK_NULL_HANDLE
    };

    uint32_t qfmind[] = { 
        vk->physDevQueues.graphicsFamily,
        vk->physDevQueues.presentFamily
    };

    if (vk->physDevQueues.graphicsFamily != vk->physDevQueues.presentFamily) {
        swapCreateInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        swapCreateInfo.queueFamilyIndexCount = 2;
        swapCreateInfo.pQueueFamilyIndices = qfmind;
    }
    else {
        swapCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }


    VkResult result;
    if ((result = vkCreateSwapchainKHR(vk->device, &swapCreateInfo, vk->vkCPUAlloc, &vkwin->swapchain)) != VK_SUCCESS) {
        VK_ERROR("Failed to create swapchain: {vkresult}", result);
        vkwin->swapchain = VK_NULL_HANDLE;
        return ERR_SYSCALL_FAIL;
    }

    vkGetSwapchainImagesKHR(vk->device, vkwin->swapchain, &vkwin->swapImageCount, NULL);

    // TODO: handle resource cleanup on failure correctly here
    vkwin->swapImages = dbc_alloc(vkwin->alloc, vkwin->swapImageCount * sizeof(VkImage));
    if (!vkwin->swapImages) {
        return ERR_ALLOC_FAIL;
    }

    vkwin->swapViews = dbc_alloc(vkwin->alloc, vkwin->swapImageCount * sizeof(VkImageView));

    if (!vkwin->swapViews) {
        return ERR_ALLOC_FAIL;
    }

    vkGetSwapchainImagesKHR(vk->device, vkwin->swapchain, &vkwin->swapImageCount, vkwin->swapImages);


    for(size_t i = 0; i < vkwin->swapImageCount; i++) {
        VkImageViewCreateInfo viewCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image = vkwin->swapImages[i],
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = vkwin->swapFormat.format,
            .components = {
                .r = VK_COMPONENT_SWIZZLE_IDENTITY,
                .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                .a = VK_COMPONENT_SWIZZLE_IDENTITY
            },
            .subresourceRange = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1
            }
        };

        if ((result = vkCreateImageView(vk->device, &viewCreateInfo, vk->vkCPUAlloc, &vkwin->swapViews[i])) != VK_SUCCESS) {
            VK_ERROR("Failed to create image view {size_t}: {vkresult}", i, result);
            return ERR_SYSCALL_FAIL;
        }
    }

    
    return ERR_SUCCESS;
}

void dbc_vkWindowSwapchainDeinit(DBCVulkanRenderer* vk, DBCOptWindow* window) {
    if (!window || !window->scope) { return; }

    VkWindowScope* vkwin = window->scope;


    if (vkwin->swapViews) {
        for(size_t i = 0; i < vkwin->swapImageCount; i++) {
            if (vkwin->swapViews[i] != VK_NULL_HANDLE) {
                vkDestroyImageView(vk->device, vkwin->swapViews[i], vk->vkCPUAlloc);
                vkwin->swapViews[i] = VK_NULL_HANDLE;
            }
        }

        dbc_free(vkwin->alloc, vkwin->swapImages);
        vkwin->swapImages = NULL;
    }
    
    if (vkwin->swapchain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(vk->device, vkwin->swapchain, vk->vkCPUAlloc);
        vkwin->swapchain = VK_NULL_HANDLE;
    }
}

ErrorCode dbc_vkWindowSwapchainResize(DBCVulkanRenderer* vk, DBCOptWindow* window) {

    dbc_vkWindowWaitNoActivity(vk, window);

    dbc_vkWindowFramebufferDeinit(vk, window);
    dbc_vkWindowSwapchainDeinit(vk, window);

    ErrorCode code;

    if ((code = dbc_vkWindowSwapchainInit(vk, window))) { return code; }
    code = dbc_vkWindowFramebufferInit(vk, window);

    return code;
}

ErrorCode dbc_vkWindowFramebufferInit(DBCVulkanRenderer* vk, DBCOptWindow* window) {
    if (!window->scope) { return ERR_INVALID_STATE; }

    ErrorCode code;
    VkResult result;

    VkWindowScope* vkwin = window->scope;

    if (vkwin->framebuffers) { return ERR_ALREADY_INIT; }

    vkwin->framebuffers = dbc_alloc(vkwin->alloc, vkwin->swapImageCount * sizeof(VkFramebuffer));
    if (!vkwin->framebuffers) {
        VK_ERROR("Failed to allocate framebuffer array");
        code = ERR_ALLOC_FAIL;
        goto fail;
    }

 
    for(size_t i = 0; i < vkwin->swapImageCount; i++) {

        VkImageView attachments[] = {
            vkwin->swapViews[i]
        };

        VkFramebufferCreateInfo frameBufferInfo = {
            .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
            .renderPass = vk->renderPass,
            .attachmentCount = 1,
            .pAttachments = attachments,
            .width = vkwin->swapExtent.width,
            .height = vkwin->swapExtent.height,
            .layers = 1
        };

        if ((result = vkCreateFramebuffer(vk->device, &frameBufferInfo, vk->vkCPUAlloc, &vkwin->framebuffers[i])) != VK_SUCCESS) {
            VK_ERROR("Failed to create framebuffer {size_t}: {vkresult}", i, result);
            code = ERR_SYSCALL_FAIL;
            goto fail;
        }

    }
    
    return ERR_SUCCESS;
fail:
    dbc_vkWindowFramebufferDeinit(vk, window);

    return code;
}

void dbc_vkWindowFramebufferDeinit(DBCVulkanRenderer* vk, DBCOptWindow* window) {
    if (!vk || !window || !window->valid || !window->scope) { return; }
    
    VkWindowScope* vkwin = window->scope;

    if (!vkwin->framebuffers) { return; }

    for(size_t i = 0; i < vkwin->swapImageCount; i++) {
        if (vkwin->framebuffers && vkwin->framebuffers[i] != VK_NULL_HANDLE) {
            vkDestroyFramebuffer(vk->device, vkwin->framebuffers[i], vk->vkCPUAlloc);
        }

    }

    dbc_free(vkwin->alloc, vkwin->framebuffers);
    vkwin->framebuffers = NULL;
}

ErrorCode dbc_vkWindowCommandBufferInit(DBCVulkanRenderer* vk, DBCOptWindow* window) {
    PARAM_CHECK(window->scope,
        return ERR_INVALID_STATE;
    )

    VkWindowScope* vkwin = window->scope;

    if (vkwin->cmdBuffers != NULL) { return ERR_ALREADY_INIT; }

    uint32_t bufferCount = vkwin->maxFrames;

    vkwin->cmdBuffers = dbc_alloc(vkwin->alloc, bufferCount * sizeof(VkCommandBuffer));
    if (!vkwin->cmdBuffers) { return ERR_ALLOC_FAIL; }

    VkCommandPoolCreateInfo poolInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
        .queueFamilyIndex = vk->physDevQueues.graphicsFamily
    };

    VkResult result;
    if ((result = vkCreateCommandPool(vk->device, &poolInfo, vk->vkCPUAlloc, &vkwin->cmdPool)) != VK_SUCCESS) {
        VK_ERROR("Failed to create command pool: {vkresult}", result);
        return ERR_SYSCALL_FAIL;
    }

    VkCommandBufferAllocateInfo bufAllocInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = vkwin->cmdPool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = bufferCount
    };

    if ((result = vkAllocateCommandBuffers(vk->device, &bufAllocInfo, vkwin->cmdBuffers)) != VK_SUCCESS) {
        VK_ERROR("Failed to allocate command buffers: {vkresult}", result);
        return ERR_SYSCALL_FAIL;
    }

    return ERR_SUCCESS;
}

void dbc_vkWindowCommandBufferDeinit(DBCVulkanRenderer* vk, DBCOptWindow* window) {
    PARAM_CHECK(window->scope,
        return;
    )

    VkWindowScope* vkwin = window->scope;

    if (vkwin->cmdPool) {
        vkDestroyCommandPool(vk->device, vkwin->cmdPool, vk->vkCPUAlloc);
        vkwin->cmdPool = VK_NULL_HANDLE;
    }

    if (vkwin->cmdBuffers) {
        dbc_free(vkwin->alloc, vkwin->cmdBuffers);
        vkwin->cmdBuffers = NULL;
    }
}

ErrorCode dbc_vkWindowSyncPrimitivesInit(DBCVulkanRenderer* vk, DBCOptWindow* window) {
    ErrorCode code; 

    VkWindowScope* vkwin = window->scope;

    uint32_t primsUsed = vkwin->maxFrames;

    if (vkwin->imgAvailSemaphores) { return ERR_ALREADY_INIT; }

    vkwin->imgAvailSemaphores = dbc_alloc(vkwin->alloc, primsUsed * sizeof(VkSemaphore));
    if (!vkwin->imgAvailSemaphores) {
        VK_ERROR("Failed to allocate image avail semaphore sync primitive array");
        dbc_vkWindowSyncPrimitivesDeinit(vk, window);
        return ERR_ALLOC_FAIL;
    }

    memset(vkwin->imgAvailSemaphores, 0, primsUsed * sizeof(*vkwin->imgAvailSemaphores));

    vkwin->imgFinishedSemaphores = dbc_alloc(vkwin->alloc, primsUsed * sizeof(VkSemaphore));
    if (!vkwin->imgFinishedSemaphores) {
        VK_ERROR("Failed to allocate image finshed semaphore sync primitive array");
        dbc_vkWindowSyncPrimitivesDeinit(vk, window);
        return ERR_ALLOC_FAIL;
    }

    memset(vkwin->imgFinishedSemaphores, 0, primsUsed * sizeof(*vkwin->imgFinishedSemaphores));


    vkwin->imgInFlight = dbc_alloc(vkwin->alloc, primsUsed * sizeof(VkFence));
    if (!vkwin->imgFinishedSemaphores) {
        VK_ERROR("Failed to allocate image in flight fence sync primitive array");
        dbc_vkWindowSyncPrimitivesDeinit(vk, window);
        return ERR_ALLOC_FAIL;
    }

    memset(vkwin->imgInFlight, 0, primsUsed * sizeof(*vkwin->imgInFlight));


    VkResult result;

    for(size_t i = 0; i < primsUsed; i++) {
        VkSemaphoreCreateInfo semaphoreInfo = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO
        };

        VkFenceCreateInfo fenceInfo = {
            .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
            .flags = VK_FENCE_CREATE_SIGNALED_BIT
        };

        if ((result = vkCreateSemaphore(vk->device, &semaphoreInfo, vk->vkCPUAlloc, &vkwin->imgAvailSemaphores[i])) != VK_SUCCESS) {
            VK_ERROR("Failed to create imgAvail semaphore {size_t}: {vkresult}", i, result);
            dbc_vkWindowSyncPrimitivesDeinit(vk, window);
            return ERR_SYSCALL_FAIL;
        }

        if ((result = vkCreateSemaphore(vk->device, &semaphoreInfo, vk->vkCPUAlloc, &vkwin->imgFinishedSemaphores[i])) != VK_SUCCESS) {
            VK_ERROR("Failed to create imgFinished semaphore {size_t}: {vkresult}", i, result);
            dbc_vkWindowSyncPrimitivesDeinit(vk, window);
            return ERR_SYSCALL_FAIL;
        }

        if ((result = vkCreateFence(vk->device, &fenceInfo, vk->vkCPUAlloc, &vkwin->imgInFlight[i])) != VK_SUCCESS) {
            VK_ERROR("Failed to create imgInFlight fence {size_t}: {vkresult}", i, result);
            dbc_vkWindowSyncPrimitivesDeinit(vk, window);
            return ERR_SYSCALL_FAIL;
        }
    }

    return ERR_SUCCESS;
}



void dbc_vkWindowSyncPrimitivesDeinit(DBCVulkanRenderer* vk, DBCOptWindow* window) {
    VkWindowScope* vkwin = window->scope;

    for(size_t i = 0; i < vkwin->maxFrames; i++) {
        if (vkwin->imgAvailSemaphores && vkwin->imgAvailSemaphores[i] != VK_NULL_HANDLE) {
            vkDestroySemaphore(vk->device, vkwin->imgAvailSemaphores[i], vk->vkCPUAlloc);
        }

        if (vkwin->imgFinishedSemaphores && vkwin->imgFinishedSemaphores[i] != VK_NULL_HANDLE) {
            vkDestroySemaphore(vk->device, vkwin->imgFinishedSemaphores[i], vk->vkCPUAlloc);
        }

        if (vkwin->imgInFlight && vkwin->imgInFlight[i] != VK_NULL_HANDLE) {
            vkDestroyFence(vk->device, vkwin->imgInFlight[i], vk->vkCPUAlloc);
        }
    }

    dbc_free(vkwin->alloc, vkwin->imgAvailSemaphores);
    dbc_free(vkwin->alloc, vkwin->imgFinishedSemaphores);
    dbc_free(vkwin->alloc, vkwin->imgInFlight);

    vkwin->imgAvailSemaphores = NULL;
    vkwin->imgFinishedSemaphores = NULL;
    vkwin->imgInFlight = NULL;
}


ErrorCode dbc_vkWindowFrameStateInit(DBCVulkanRenderer* vk, DBCOptWindow* window) {
    VkWindowScope* vkwin = window->scope;

    if (vkwin->framestates) { return ERR_ALREADY_INIT; }

    vkwin->framestates = dbc_alloc(vkwin->alloc, vkwin->maxFrames * sizeof(VkFrameState));
    if (!vkwin->framestates) {
        VK_ERROR("Failed to allocate window frame state array");
        return ERR_ALLOC_FAIL;
    }

    memset(vkwin->framestates, 0, vkwin->maxFrames * sizeof(*vkwin->framestates));

    return ERR_SUCCESS;
}

void dbc_vkwWindowFrameStateDeinit(DBCVulkanRenderer* vk, DBCOptWindow* window) {
    VkWindowScope* vkwin = window->scope;
    dbc_free(vkwin->alloc, vkwin->framestates);
    vkwin->framestates = NULL;
}


void dbc_vkWindowWaitNoActivity(DBCVulkanRenderer* vk, DBCOptWindow* window) {
    VkWindowScope* vkwin = window->scope;

    #if 1
    VkResult result;

    for(size_t i = 0; i < vkwin->maxFrames; i++) {
        if ((result = vkGetFenceStatus(vk->device, vkwin->imgInFlight[i])) == VK_NOT_READY) {
            if ((result = vkWaitForFences(vk->device, 1, &vkwin->imgInFlight[i], VK_TRUE, 100000)) != VK_SUCCESS) {
                VK_WARN("Failed to wait for all fences ({vkresult}). Crash or hang incoming?", result);
            }
        }
    }

    #else
    vkDeviceWaitIdle(vk->device);
    return;
    #endif
}


VkSwapSupportDetails* dbc_vkSwapSupportQuery(DBCVulkanRenderer* vk, DBCAllocator* allocator, VkWindowScope* vkwin, VkPhysicalDevice physDev) {
    VkSwapSupportDetails* swapSupport = dbc_vkSwapSupportDetailsInit(allocator);
    if (!swapSupport) { return NULL; }

    swapSupport = dbc_vkSwapSupportDetailsInit(vk->tAlloc);

    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physDev, vkwin->surface, &swapSupport->capabilities);

    uint32_t physDefFmtCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physDev, vkwin->surface, &physDefFmtCount, NULL);

    if (physDefFmtCount != 0) {
        swapSupport->formatCount = physDefFmtCount;
        swapSupport->formats = dbc_alloc(swapSupport->allocator, physDefFmtCount * sizeof(VkFormat));

        if (!swapSupport->formats) {
            VK_ERROR("Failed to allocate swapSupport->formats");
            dbc_vkSwapSupportDetailsDeinit(swapSupport);
            return NULL;
        }

        vkGetPhysicalDeviceSurfaceFormatsKHR(physDev, vkwin->surface, &physDefFmtCount, swapSupport->formats);
    }

    uint32_t physDefPresentModeCount = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(physDev, vkwin->surface, &physDefPresentModeCount, NULL);

    if (physDefPresentModeCount > 0) {
        swapSupport->presentModeCount = physDefPresentModeCount;
        swapSupport->presentModes = dbc_alloc(swapSupport->allocator, physDefPresentModeCount * sizeof(VkPresentModeKHR));

        if (!swapSupport->presentModes) {
            VK_ERROR("Failed to allocate swapSupport->presentModes");
            dbc_vkSwapSupportDetailsDeinit(swapSupport);
            return NULL;
        }

        vkGetPhysicalDeviceSurfacePresentModesKHR(physDev, vkwin->surface, &physDefPresentModeCount, swapSupport->presentModes);
    }

    return swapSupport;
}



VkSwapSupportDetails* dbc_vkSwapSupportDetailsInit(DBCAllocator* allocator) {
    VkSwapSupportDetails* newDetails = dbc_alloc(allocator, sizeof(VkSwapSupportDetails));
    if (!newDetails) { return NULL; }

    memset(newDetails, 0, sizeof(*newDetails));

    newDetails->allocator = allocator;

    return newDetails;
}

VkSwapSupportDetails* dbc_vkSwapSupportDetailsClone(VkSwapSupportDetails* details, DBCAllocator* allocator) {
    VkSwapSupportDetails* newDetails = dbc_alloc(allocator, sizeof(VkSwapSupportDetails));
    if (!newDetails) { return NULL; }

    *newDetails = *details;
    newDetails->allocator = allocator;

    size_t fmtBytes = details->formatCount * sizeof(VkFormat);
    size_t pmodeBytes = details->presentModeCount * sizeof(VkPresentModeKHR);

    newDetails->formats = dbc_alloc(allocator, fmtBytes);
    if (!newDetails->formats) {
        dbc_free(allocator, newDetails);
        return NULL;
    }

    newDetails->presentModes = dbc_alloc(allocator, pmodeBytes);
    if (!newDetails->presentModes) {
        dbc_free(allocator, newDetails->formats);
        dbc_free(allocator, newDetails);
        return NULL;
    }

    memcpy(newDetails->formats, details->formats, fmtBytes);
    memcpy(newDetails->presentModes, details->presentModes, pmodeBytes);

    return newDetails;
}

void dbc_vkSwapSupportDetailsDeinit(VkSwapSupportDetails* details) {
    if (!details || !details->allocator) { return;}

    dbc_free(details->allocator, details->formats);
    dbc_free(details->allocator, details->presentModes);
    dbc_free(details->allocator, details);
}

CPPEND