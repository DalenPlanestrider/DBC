#ifndef DBC_VKRENDERER_H
#define DBC_VKRENDERER_H

#include "dbc/core/log.h"
#include "dbc/render/renderapi.h"
#include "dbc/render/vulkan/volk.h"

#include "dbc/render/vulkan/vkwindowmanager.h"
#include "dbc/render/vulkan/vkassetstorage.h"
#include "dbc/render/vulkan/vkphysdevinfo.h"
#include "dbc/render/vulkan/vkallocator.h"
#include "dbc/render/vulkan/vkextensionmanager.h"

#ifndef VK_FLIP_VIEWPORT
#define VK_FLIP_VIEWPORT 0
#endif

/** A set of data used globally by vulkan. Several vulkan-initialized objects that need vulkan-deinited. */
typedef struct VkGlobalData {
    VkInstance instance;                            // Requires vulkan cleanup
    VkAllocationCallbacks* cpualloc;
    VkDebugUtilsMessengerEXT debugMessenger;        // Requires vulkan cleanup

    VkPhysicalDeviceInfo physicalDeviceInfo;

    VkDevice device;                                // Requires vulkan cleanup
    VkQueue graphicsQueue;
    VkQueue presentFamily;
} VkGlobalData;

// Primary "class" of this file
/** The core vulkan render. Dynamically allocated, and manages many child objects. */
typedef struct VkRenderer {
    DBCRendererVtable vtable;
    DBCAllocator* alloc;
    DBCLog vklog;

    VkExtensionManager extensions;
    VkGlobalData global;
    VkWindowManager windowManager;
    VkAssetStorage assetStorage;
    VkAllocator* gpuAllocator;

} VkRenderer;

/** Create a vulkan renderer in the memory provided by the supplied allocator
 * @param allocator The allocator to use
 * @return An Opt with a valid vtable, or an error code
 */
DBCOptRenderer dbc_vulkanCreate(DBCAllocator* allocator);

#endif //DBC_VKRENDERER_H
