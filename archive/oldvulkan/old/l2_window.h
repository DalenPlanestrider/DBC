#ifndef DBC_VULKAN_WINDOW_H
#define DBC_VULKAN_WINDOW_H

#include "dbc/window.h"
#include "dbc/render/vulkan/l1_base.h"

typedef struct VkSwapSupportDetails {
    DBCAllocator* allocator;
    VkSurfaceCapabilitiesKHR capabilities;
    VkSurfaceFormatKHR* formats;
    size_t formatCount;
    VkPresentModeKHR* presentModes;
    size_t presentModeCount;
} VkSwapSupportDetails;

typedef struct VkFrameState {
    ssize_t boundMaterial;
    ssize_t boundPipeline;
    ssize_t boundMesh;
    ssize_t boundTextures[DBC_MAX_MATERIAL_TEXTURES];
} VkFrameState;


typedef struct VkWindowScope {
    DBCAllocator* alloc;
    DBCVulkanRenderer* renderer;

    VkSurfaceKHR surface;
    VkSwapchainKHR swapchain;
    VkSwapSupportDetails* swapSupportDetails;
    VkSurfaceFormatKHR swapFormat;
    VkPresentModeKHR swapPresentMode;
    VkExtent2D swapExtent;
    uint32_t swapImageCount;
    VkClearValue clearColor;

    VkImage* swapImages;
    VkImageView* swapViews;
    VkSemaphore* imgAvailSemaphores;
    VkSemaphore* imgFinishedSemaphores;
    VkFence* imgInFlight;

    VkFramebuffer* framebuffers;
    VkFrameState* framestates;

    size_t curFrame;
    size_t maxFrames;
    uint32_t imgIndex;

    VkCommandPool cmdPool;
    VkCommandBuffer* cmdBuffers;
} VkWindowScope;

VkSwapSupportDetails* dbc_vkSwapSupportDetailsInit(DBCAllocator* allocator);
VkSwapSupportDetails* dbc_vkSwapSupportDetailsClone(VkSwapSupportDetails* details, DBCAllocator* allocator);
void dbc_vkSwapSupportDetailsDeinit(VkSwapSupportDetails* details);

VkSwapSupportDetails* dbc_vkSwapSupportQuery(DBCVulkanRenderer* vk, DBCAllocator* allocator, VkWindowScope* vkwin, VkPhysicalDevice physDev);


ssize_t dbc_vkWindowExtensions(DBCOptWindow* window, const char** nullable extensionsOut);

ErrorCode dbc_vkWindowSurfaceInit(DBCVulkanRenderer* vk, DBCOptWindow* window);
void dbc_vkWindowSurfaceDeinit(DBCVulkanRenderer* vk, DBCOptWindow* window);   

ErrorCode dbc_vkWindowSwapchainInit(DBCVulkanRenderer* vk, DBCOptWindow* window);
void dbc_vkWindowSwapchainDeinit(DBCVulkanRenderer* vk, DBCOptWindow* window);

ErrorCode dbc_vkWindowFramebufferInit(DBCVulkanRenderer* vk, DBCOptWindow* window);
void dbc_vkWindowFramebufferDeinit(DBCVulkanRenderer* vk, DBCOptWindow* window);

ErrorCode dbc_vkWindowSyncPrimitivesInit(DBCVulkanRenderer* vk, DBCOptWindow* window);
void dbc_vkWindowSyncPrimitivesDeinit(DBCVulkanRenderer* vk, DBCOptWindow* window);

ErrorCode dbc_vkWindowCommandBufferInit(DBCVulkanRenderer* vk, DBCOptWindow* window);
void dbc_vkWindowCommandBufferDeinit(DBCVulkanRenderer* vk, DBCOptWindow* window);

ErrorCode dbc_vkWindowFrameStateInit(DBCVulkanRenderer* vk, DBCOptWindow* window);
void dbc_vkwWindowFrameStateDeinit(DBCVulkanRenderer* vk, DBCOptWindow* window);

void dbc_vkWindowWaitNoActivity(DBCVulkanRenderer* vk, DBCOptWindow* window);

ErrorCode dbc_vkWindowSwapchainResize(DBCVulkanRenderer* vk, DBCOptWindow* window);

#endif //DBC_VULKAN_WINDOW_H