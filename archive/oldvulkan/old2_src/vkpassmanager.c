#include "dbc/render/vulkan/vkpassmanager.h"

#include <dbc/render/vulkan/vkrenderer.h>

#define ATTACHMENT_OPTIONS 3
#define MAX_PASSES ((1 << ATTACHMENT_OPTIONS) - 1)

VkRenderPass __dbc_vkPassManGetPass(VkPassManager* self, DBCWindowAttachments attachments) {
    return VK_NULL_HANDLE;
}

void __dbc_vkPassManDeinit(VkPassManager* self) {

}

ErrorCode dbc_vkPassManagerInit(VkRenderer* renderer, VkPassManager* pm) {
    return ERR_NOT_IMPLEMENTED;
    pm->parent = renderer;
    pm->passes = dbc_alloc(pm->parent->alloc, MAX_PASSES * sizeof(VkRenderPass));
    if (!pm->passes) { return ERR_ALLOC_FAIL; }

    VkAttachmentDescription attachmentDescriptions[ATTACHMENT_OPTIONS];

    for(uint32_t i = 0; i < MAX_PASSES; i++) {

        VkRenderPassCreateInfo createInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
            .attachmentCount = ATTACHMENT_OPTIONS,

        };
    }
}
