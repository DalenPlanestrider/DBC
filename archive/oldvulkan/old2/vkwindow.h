#ifndef DBC_VKWINDOW_H
#define DBC_VKWINDOW_H

#include "dbc/system/time.h"
#include "dbc/render/vulkan/vkmaterial.h"
#include "dbc/render/vulkan/vkutilfuncs.h"
#include "dbc/render/vulkan/vkallocator.h"
#include "dbc/container/bindingsparsearray.h"
#include "dbc/container/stablesparsearray.h"

#define VK_WINDOW_TRANSFERBUF_BASE_SIZE 1024
#define VK_DESCRIPTOR_POOL_MAX_SETS 512

struct VkCompositeFramebuffer;
typedef struct VkCompositeFramebuffer VkCompositeFramebuffer;

struct VkWindowState;
typedef struct VkWindowState VkWindowState;

struct VkWindowSyncObjects;
typedef struct VkWindowSyncObjects VkWindowSyncObjects;

struct VkFrameState;
typedef struct VkFrameState VkFrameState;

struct VkWindowData;
typedef struct VkWindowData VkWindowData;

#define VK_FRAMEBUFFER_ATTACHMENTS 3

#define VK_FRAMEBUFFER_COLOR_INDEX 0
#define VK_FRAMEBUFFER_DEPTH_INDEX 1
#define VK_FRAMEBUFFER_STENCIL_INDEX 2

typedef enum {
    VK_FRAMEBUFFER_FORMAT_UNDEFINED,
    VK_FRAMEBUFFER_FORMAT_ATTACHMENT_OPTIMAL,
    VK_FRAMEBUFFER_FORMAT_PRESENT
} VkFramebufferFormat;

/** Essentially a framebuffer. When using dynamic rendering, the
 * actual framebuffer field isn't used, but the rest are.
 *
 * The color attachment is NOT created, it's taken from the swapchain,
 * and should NOT be destroyed with the others
 */
struct VkCompositeFramebuffer {
    VkImage attachments[VK_FRAMEBUFFER_ATTACHMENTS];
    VkImageView views[VK_FRAMEBUFFER_ATTACHMENTS];
    VkFramebufferFormat format[VK_FRAMEBUFFER_ATTACHMENTS];
    VkFramebuffer framebuffer;
};

/** Global state for the whole window */
struct VkWindowState {
    Timestamp lastResize;
    Timestamp resizeDebounce;

    mat4 ortho;
    uint32_t orthoGeneration;

    VkSurfaceKHR surface;
    VkExtent2D swapExtent;
    VkSwapchainKHR swapChain;

    DBCWindowAttachments attachments;
    VkCommandPool cmdPool;

    DBCStableSparseArray descriptorPools;
    ssize_t currentPool;

    VkAllocBuffer transferBuffer;
    VkCommandBuffer transferCmdBuffer;
};

/** Per-frame sync objects */
struct VkWindowSyncObjects {
    VkFence* inFlightFences;
    VkSemaphore* imgAvailSems;
    VkSemaphore* imgFinishedSems;
};

typedef struct {
    ErrorCode (*bindMaterial)(VkFrameState* self, VkRenderer* renderer, VkWindowData* windowData, ResourceHandle material);
} VkFramestateVtable;

/** A fixed-size descriptor pool, so that they can be allocated in chunks */
typedef struct {
    VkDescriptorPool pool;
    size_t max;
    size_t created;
    size_t inUse;
} VkDescriptorPoolChunk;

/** A GPU-side UBO for use by a material, on a given frame. They're stored in the FrameState's binding sparse array */
typedef struct {
    VkAllocBuffer gpuBuffer;
    uint32_t generation;
    VkDescriptorSet set;
    ssize_t poolChunkIndex;
} VkGPUMaterialFrameUBO;

/** A given frame's individual state, including command buffer, and material UBO management */
struct VkFrameState {
    DBCWindowAttachments currentPass;
    ResourceHandle currentMaterial;
    ResourceHandle currentShader;
    ResourceHandle currentMesh;

    VkCommandBuffer commandBuffer;

    DBCBindingSparseArray materialFrameUBOS;

    VkFramestateVtable vtable;
};

struct VkWindowStateVtable {
    ErrorCode (*createSurface)(VkWindowData* self);
    ErrorCode (*createSwapchain)(VkWindowData* self);
    ErrorCode (*createPoolsAndBuffers)(VkWindowData* self);
    ErrorCode (*createFrameBufffers)(VkWindowData* self);
    ErrorCode (*createFrameStates)(VkWindowData* self);
    ErrorCode (*createSyncPrimitives)(VkWindowData* self);

    void (*destroySurface)(VkWindowData* self);
    void (*destroySwapchain)(VkWindowData* self);
    void (*destroyPoolsAndBuffers)(VkWindowData* self);
    void (*destroyFrameBuffers)(VkWindowData* self);
    void (*destroyFrameStates)(VkWindowData* self);
    void (*destroySyncPrimitives)(VkWindowData* self);

    ErrorCode (*recreateSwapchain)(VkWindowData* self, bool force);
    ErrorCode (*waitInactive)(VkWindowData* self);

    void (*deinit)(VkWindowData* self);
};

struct VkWindowUtilVtable {
    ErrorCode (*ensureTransferBufferSize)(VkWindowData* self, VkRenderer* renderer, size_t size);
    ErrorCode (*memToGPUBuffer)(VkWindowData* self, VkRenderer* renderer, VkAllocBuffer* buffer, const void* data, size_t size, size_t offset);
    ErrorCode (*memToGPUImage)(VkWindowData* self, VkRenderer* renderer, VkAllocImage* image, const void* data, size_t size);
};


struct VkWindowFrameVtable {
    ErrorCode (*nextFrame)(VkWindowData* self, VkRenderer* renderer);
    VkFrameState* (*currentFrameState)(VkWindowData* self);
    VkCompositeFramebuffer* (*currentFrameBuffer)(VkWindowData* self);
    ErrorCode (*presentCurrentFrame)(VkWindowData* self, VkRenderer* renderer);
};

struct VkWindowData {
    VkRenderer* renderer;
    DBCOptWindow* parentWindow;
    DBCAllocator* allocator;

    size_t imgCount;
    size_t framesInFlight;
    size_t currentFrame;
    uint32_t imgIndex;

    VkWindowState windowState;
    VkWindowSyncObjects windowSync;

    VkFrameState* frameStates;
    VkCompositeFramebuffer* framebuffers;

    struct VkWindowFrameVtable frameManagement;
    struct VkWindowStateVtable stateManagement;
    struct VkWindowUtilVtable util;
};

VkWindowData* dbc_vkWindowDataInit(DBCOptWindow* window, uint32_t framesInFlight, DBCWindowAttachments attachments);

#endif //DBC_VKWINDOW_H
