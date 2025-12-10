#ifndef DBC_VKRENDERSOURCE_H
#define DBC_VKRENDERSOURCE_H

#include "dbc/render/render.h"
#include "dbc/render/vulkan/vkcore.h"

typedef enum DBCVkSourceAttachments {
    DBCVK_ATTACHMENT_NONE = 0x00,
    DBCVK_ATTACHMENT_COLOR = 0x01,
    DBCVK_ATTACHMENT_DEPTH_STENCIL = 0x02,
    DBCVK_ATTACHMENT_ALL = 0x03
} DBCVkSourceAttachments;

static inline DBCVkSourceAttachments dbc_vkSourceAttachmentFromDBCSourceAttachment(DBCRenderSourceAttachments attachments) {
    DBCVkSourceAttachments output = DBCVK_ATTACHMENT_NONE;

    for(size_t i = 0; i < DBC_ATTACHMENT_COUNT; i++) {
        DBCRenderSourceAttachments flag = (1u << i);

        if (attachments & flag) {
            switch(flag) {
                case DBC_ATTACHMENT_COLOR: output |= DBCVK_ATTACHMENT_COLOR; break;

                case DBC_ATTACHMENT_DEPTH:
                case DBC_ATTACHMENT_STENCIL:
                    output |= DBCVK_ATTACHMENT_DEPTH_STENCIL;
                    break;
                default:
                    DBC_ASSERT(false, "Attachment flag not handled in attachment -> vkattachment processing");
            }
        }
    }

    return output;
}

typedef enum {
    DBCVK_SOURCE_FLAG_NONE = 0,
    DBCVK_SOURCE_FLAG_DYNAMIC_SIZE = 0x01,
    DBCVK_SOURCE_FLAG_USES_SWAPCHAIN = 0x02,
    DBCVK_SOURCE_FLAG_ALLOWS_ALPHA = 0x04,
} DBCVkSourceFlags;

typedef enum {
    DBCVK_FRAMEBUFFER_FORMAT_UNDEFINED,
    DBCVK_FRAMEBUFFER_FORMAT_PRESENT,
    DBCVK_FRAMEBUFFER_FORMAT_ATTACHMENT_OPTIMAL,
} DBCVkFramebufferLayout;

typedef enum {
    DBCVK_ATTACHMENT_COLOR_INDEX = 0,
    DBCVK_ATTACHMENT_DEPTH_STENCIL_INDEX = 1,
} DBCVkAttachmentIndex;

struct DBCVkFramebuffer {
    DBCVkSourceAttachments attachmentFlags;

    VkImage attachments[DBCVK_MAX_ATTACHMENTS];
    VkImageView views[DBCVK_MAX_ATTACHMENTS];
    VkFormat formats[DBCVK_MAX_ATTACHMENTS];
    VkImageLayout layouts[DBCVK_MAX_ATTACHMENTS];

    VkCommandBuffer commandBuffer;
    VkFramebuffer framebuffer;

    uint32_t generation;
};

typedef struct DBCVkFramebuffer DBCVkFramebuffer;

struct DBCVkRenderSource {
    DBCRenderSource base;
    DBCVkSourceFlags flags;
    DBCVkSourceAttachments attachmentFlags;
    uint32_t id;

    DBCVkFramebuffer* framebuffers;
    size_t framebufferCount;

    VkSemaphore* available;
    VkSemaphore* finished;
    VkFence* inFlight;

    VkCommandPool commandPool;
    VkSwapchainKHR swapchain; // May be null for sources not used on windows
    VkExtent2D extent;
    uint32_t desiredImages;

    uint32_t curFrame, maxFrames, fbIndex;

    float depth;
    float clearColor[4];
};

ErrorCode dbc_vkSourceInit(DBCVkSystem* system, DBCRenderBuilder* builder, size_t index, DBCVkRenderSource* src);
void dbc_vkSourceDeinit(DBCVkRenderSource* source);


ErrorCode dbc_vkFramebufferTransitionFormat(
    DBCVkFramebuffer* framebuffer,
    DBCVkSourceAttachments attachments,
    DBCVkFramebufferLayout framebufferLayout
);

DBCVkFramebuffer* dbc_vkSourceCurrentFrame(const DBCVkRenderSource* source);
DBCVkFramebuffer* dbc_vkSourceStartFrame(DBCVkRenderSource* source);
void dbc_vkSourceEndFrame(DBCVkRenderSource* source);
ErrorCode dbc_vkSourceWaitIdle(DBCVkRenderSource* source);

ErrorCode dbc_vkWindowResizeCallback(DBCWindow* window);

#endif //DBC_VKRENDERSOURCE_H
