#ifndef DBC_VKPASSMANAGER_H
#define DBC_VKPASSMANAGER_H

#include "dbc/core/core.h"
#include "dbc/render/vulkan/volk.h"
#include "dbc/render/render.h"

// TODO: the pass manager will be used on systems that don't support dynamic rendering

struct VkRenderer;
typedef struct VkRenderer VkRenderer;

struct VkPassManager;
typedef struct VkPassManager VkPassManager;

struct VkPassManager {
    VkRenderer* parent;

    VkRenderPass* passes;
    size_t passCount;

    VkRenderPass (*getPass)(VkPassManager* self, DBCWindowAttachments attachments);
    void (*deinit)(VkPassManager* self);
};

ErrorCode dbc_vkPassManagerInit(VkRenderer* renderer, VkPassManager* pmOut);

#endif //DBC_VKPASSMANAGER_H
