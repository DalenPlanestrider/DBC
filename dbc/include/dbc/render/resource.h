#ifndef DBC_RENDER_RESOURCE_H
#define DBC_RENDER_RESOURCE_H

#include "dbc/core/core.h"

typedef struct DBCResource {
    uint32_t id;
    uint32_t generation;
    uint8_t type;
} DBCResource;

static inline bool dbc_resourceIsValid(DBCResource resource) {
    return resource.type != 0;
}

static inline bool dbc_resourceEqual(DBCResource a, DBCResource b) {
    return a.id == b.id && a.generation == b.generation && a.type == b.type;
}

#if DBC_CPP
#define DBC_INVALID_RESOURCE {0, 0, 0}
#else
#define DBC_INVALID_RESOURCE (DBCResource){0, 0, 0}
#endif

// Basic in-memory resources
#define DBC_RESOURCE_TYPE_NONE 0
#define DBC_RESOURCE_TYPE_TEXT 1
#define DBC_RESOURCE_TYPE_JSON 2
#define DBC_RESOURCE_TYPE_BINARY 3
#define DBC_RESOURCE_TYPE_AUDIO 4

// GPU-side resources
#define DBC_RESOURCE_TYPE_GPU_BUFFER 5
#define DBC_RESOURCE_TYPE_GPU_IMAGE 6
#define DBC_RESOURCE_TYPE_GPU_SAMPLER 7
#define DBC_RESOURCE_TYPE_GPU_IMAGE_VIEW 8
#define DBC_RESOURCE_TYPE_GPU_DESCRIPTOR_POOL 9
#define DBC_RESOURCE_TYPE_GPU_DESCRIPTOR_SET 10
#define DBC_RESOURCE_TYPE_GPU_RENDER_PASS 11
#define DBC_RESOURCE_TYPE_GPU_FRAMEBUFFER 12
#define DBC_RESOURCE_TYPE_GPU_RENDERSOURCE 13
#define DBC_RESOURCE_TYPE_GPU_RENDERTARGET 14
#define DBC_RESOURCE_TYPE_GPU_SWAPCHAIN 15


// Composite resources
#define DBC_RESOURCE_TYPE_TEXTURE 16
#define DBC_RESOURCE_TYPE_MESH 17
#define DBC_RESOURCE_TYPE_MODEL 18
#define DBC_RESOURCE_TYPE_SHADER 19
#define DBC_RESOURCE_TYPE_MATERIAL 20
#define DBC_RESOURCE_TYPE_TEXT_BUFFER 21
#define DBC_RESOURCE_TYPE_FONT 22
#define DBC_RESOURCE_TYPE_RESOURCE_POOL 23

#endif //DBC_RENDER_RESOURCE_H