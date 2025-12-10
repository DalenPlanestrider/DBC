#ifndef DBC_VKRENDERTARGET_H
#define DBC_VKRENDERTARGET_H

#include "dbc/input/window.h"
#include "dbc/render/render.h"
#include "dbc/render/vulkan/vkcore.h"

struct DBCVkRenderTarget {
    uint32_t id;
    uint32_t source;
    uint32_t frame;
    uint32_t generation;

    uint8_t type;
    union {
        struct {
            DBCWindow* window;
            VkSurfaceKHR surface;
            VkSurfaceFormatKHR surfaceFormat;
            VkPresentModeKHR presentMode;
            VkExtent2D swapExtent;
            float clearColor[4];
        } windowData;

        DBCMemFramebuffer membuf;
    } as;
};

#endif //DBC_VKRENDERTARGET_H
