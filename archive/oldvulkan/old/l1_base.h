#ifndef DBC_VULKAN_BASE_H
#define DBC_VULKAN_BASE_H

#include "dbc/core.h"
#include "dbc/string.h"
#include "dbc/window.h"
#include "dbc/log.h"

#include "dbc/render/renderapi.h"

#include "dbc/render/vulkan/volk.h"

CPPGUARD
#if DBC_DEBUG
#define VK_VERBOSE(...) dbc_logWrite(vklog, DBC_LOGLEVEL_VERBOSE, __VA_ARGS__)
#define VK_TRACE(...)   dbc_logWrite(vklog, DBC_LOGLEVEL_TRACE, __VA_ARGS__)
#define VK_INFO(...)    dbc_logWrite(vklog, DBC_LOGLEVEL_INFO, __VA_ARGS__)
#define VK_WARN(...)    dbc_logWrite(vklog, DBC_LOGLEVEL_WARN, __VA_ARGS__)
#define VK_ERROR(...)   dbc_logWrite(vklog, DBC_LOGLEVEL_ERROR, __VA_ARGS__)

extern DBCLog vklog;

#else
#define VK_VERBOSE(...)
#define VK_TRACE(...)
#define VK_INFO(...)
#define VK_WARN(...)
#define VK_ERROR(...)
#endif



// Flip to use OpenGL coordinates
#define VK_FLIP_VIEWPORT 1


typedef struct VkPhysDevQueues {
    uint32_t graphicsFamily;
    bool graphicsPresent;
    uint32_t presentFamily;
    bool presentPresent;
} VkPhysDevQueues;

struct VkAssets;
typedef struct VkAssets VkAssets;

struct VkAllocator;
typedef struct VkAllocator VkAllocator;

typedef struct DBCVulkanRenderer {
    DBCRenderer base;
    DBCAllocator* selfAllocator;

    DBCArena defaultTemp;
    size_t windowCount;

    DBCAllocator* pAlloc;   // Persistent allocator, for things that need to live for the duration of vulkan's use
    DBCAllocator* tAlloc;   // Temporary allocator, for things that only need to live for the duration of a single function

    VkAllocationCallbacks* vkCPUAlloc; // The vulkan CPU ram allocator - used for variables in this code

    VkInstance instance;
    VkDebugUtilsMessengerEXT debugMessenger;

    VkPhysicalDevice physDev;
    VkPhysDevQueues physDevQueues;

    VkDevice device;
    VkQueue graphicsQueue;
    VkQueue presentQueue;

    VkRenderPass renderPass; // All windows/pipelines use the same render pass

    VkAssets* assets;
    VkAllocator* gpuAllocator;  // The vulkan GPU vram allocator - used for allocating resources on the GPU
} DBCVulkanRenderer;

DBCRendererVtable* dbc_vulkanInit(DBCAllocator* allocator);


CPPEND

#endif //DBC_VULKAN_BASE_H