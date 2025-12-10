#ifndef DBC_VKSETMANAGER_H
#define DBC_VKSETMANAGER_H

#include "dbc/linalg.h"

// Occupies set 0 as a UBO
typedef struct VkSetGlobal {
    float dbc_globalTime;
    float dbc_deltaTime;
} VkSetGlobal;

// Occupies set 1 as a UBO
typedef struct VkSetRenderPass {
    mat4 dbc_view;
    mat4 dbc_projection;
    vec2 dbc_frameSize;
    uint32_t dbc_passType;
} VkSetRenderPass;

// Occupies set 2 as a UBO
// Material sets are introspected

// Occupies set 3 as an SSBO
typedef struct VkUIElement {
    vec2 dbc_position;
    vec2 dbc_size;
    vec4 dbc_color;
    vec4 dbc_texCoord;
    float dbc_rounding;
    float dbc_zIndex;
    int dbc_texIndex;
} VkUIElement;

/* Currently unused, would occupy set 3
typedef struct VkSetMesh {

} VkSetMesh;
*/

struct VkSetManager;
typedef struct VkSetManager VkSetManager;

struct VkRenderer;
typedef struct VkRenderer VkRenderer;

struct DBCOptWindow;
typedef struct DBCOptWindow DBCOptWindow;

struct VkSetManager {
    VkRenderer* parent;
    DBCOptWindow* associatedWindow;

    VkSetGlobal currentGlobal;
    uint32_t globalIndex;

    VkSetRenderPass currentRenderPass;
    uint32_t renderPassIndex;
};

#endif //DBC_VKSETMANAGER_H
