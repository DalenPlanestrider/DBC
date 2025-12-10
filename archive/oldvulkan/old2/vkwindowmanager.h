#ifndef DBC_VKWINDOWMANAGER_H
#define DBC_VKWINDOWMANAGER_H

#include "dbc/window/window.h"
#include "dbc/render/vulkan/volk.h"
#include "dbc/render/vulkan/vkallocator.h"
#include "dbc/render/render.h"
#include "dbc/render/vulkan/vkwindow.h"

#define VK_FRAMES_IN_FLIGHT 2

struct VkRenderer;
typedef struct VkRenderer VkRenderer;

struct VkWindowManager;
typedef struct VkWindowManager VkWindowManager;

struct VkWindowManager {
    VkRenderer* parent;

    DBCAllocator* alloc;
    DBCOptWindow** windows;
    DBCOptWindow* activeWindow;
    size_t windowCount;
    size_t windowCap;

    VkRenderPass renderPass;

    ErrorCode (*bindWindow)(VkWindowManager* self, DBCOptWindow* window, bool isFirstBinding, DBCWindowAttachments attachments);
    ErrorCode (*unbindWindow)(VkWindowManager* self, DBCOptWindow* window);
    ErrorCode (*makeActive)(VkWindowManager* self, DBCOptWindow* window);
    VkWindowData* (*windowData)(VkWindowManager* self, DBCOptWindow* window);
    ErrorCode (*waitWindowInactive)(VkWindowManager* self, DBCOptWindow* window);
    void (*deinit)(VkWindowManager* self);
};

ErrorCode dbc_vkWindowManagerInit(VkWindowManager* winman, VkRenderer* renderer);

#endif //DBC_VKWINDOWMANAGER_H
