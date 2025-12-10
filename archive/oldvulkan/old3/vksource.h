#ifndef DBC_VKSOURCE_H
#define DBC_VKSOURCE_H

#include "dbc/render/vulkan/vkcore.h"

typedef enum DBCVkSourceAttachments {
    DBCVK_ATTACHMENT_NONE = 0x00,
    DBCVK_ATTACHMENT_COLOR = 0x01,
    DBCVK_ATTACHMENT_DEPTH_STENCIL = 0x02,
    DBCVK_ATTACHMENT_ALL = 0x03
} DBCVkSourceAttachments;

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

struct DBCVkFramebuffer {
    DBCVkSourceAttachments attachmentFlags;

    DBCVkImage attachments[DBCVK_ATTACHMENT_COUNT];
    VkImageView views[DBCVK_ATTACHMENT_COUNT];
    VkFormat formats[DBCVK_ATTACHMENT_COUNT];
    VkImageLayout layouts[DBCVK_ATTACHMENT_COUNT];

    VkCommandBuffer commandBuffer;
    VkFramebuffer framebuffer;

    uint32_t generation;

    struct {
        DBCResourceHandle material;
        DBCResourceHandle shader;
        DBCResourceHandle mesh;
        DBCResourceHandle textures[DBCVK_MATERIAL_MAX_TEXTURES];
    } state;
};

ErrorCode dbc_vkFramebufferTransitionFormat(
    DBCVkFramebuffer* framebuffer,
    DBCVkSourceAttachments attachments,
    DBCVkFramebufferLayout framebufferLayout
);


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
    uint32_t windowID;
    VkExtent2D extent;
    uint32_t desiredImages;

    // use curFrame to index available/finished/inFlight, and fbIndex to index framebuffers
    uint32_t curFrame, maxFrames, fbIndex;

    float depth;
};

DBCVkSourceAttachments dbc_vkSourceAttachmentFromDBCSourceAttachment(DBCRenderSourceAttachments attachments);
DBCVkFramebuffer* dbc_vkSourceCurrentFrame(const DBCVkRenderSource* source);
DBCVkFramebuffer* dbc_vkSourceStartFrame(DBCVkRenderSource* source);
void dbc_vkSourceEndFrame(DBCVkRenderSource* source);
ErrorCode dbc_vkSourceWaitIdle(DBCVkRenderSource* source);

ErrorCode dbc_vkWindowResizeCallback(DBCWindow* window);

#endif //DBC_VKSOURCE_H
