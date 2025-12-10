#ifndef DBC_VULKAN_DISPATCH_H
#define DBC_VULKAN_DISPATCH_H

#include "dbc/render/render.h"

ErrorCode dbc_vulkankDispatchCommand(DBCRendererVtable* vk, DBCOptWindow* window, DBCRenderCommand* command);

#endif //DBC_VULKAN_DISPATCH_H