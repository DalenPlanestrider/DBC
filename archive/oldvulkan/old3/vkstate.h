#ifndef DBC_VKSTATE_H
#define DBC_VKSTATE_H

#include "dbc/render/vulkan/vkcore.h"

#include "dbc/system/time.h"
#include "dbc/container/uintmap.h"



// Set 0, binding 0
struct DBCVkSetGlobalData;
typedef struct DBCVkSetGlobalData DBCVkSetGlobalData;
struct DBCVkSetGlobalData {
    float time, delta;
    uint32_t frame;
    float brightness;
    float gamma;
    uint8_t _padding[sizeof(float) * 3];
};


// Set 1, binding 0
struct DBCVkSetPassData;
typedef struct DBCVkSetPassData DBCVkSetPassData;

struct DBCVkSetPassData {
    uint32_t attachmentFlags;
    uint32_t drawingTo;
    uint8_t _padding[8];
    mat4 view;
    mat4 projection;
    mat4 screenspace;
    vec4 resolution;
};

// Set 2, binding 0
// Arbitrary binary blob for materials

typedef struct {
    mat4 transform;
} DBCVkSetSingleMeshData;

typedef struct {
    vec4 color;
    float x, y, w, h, rounding;
    bool isTextured;
} DBCVkSetSingleSquircleData;

// set 3, binding 0
// Varies by shader/draw call type
typedef struct {
    uint32_t type;

    union {
        DBCVkSetSingleMeshData singleMesh;
        DBCVkSetSingleSquircleData singleSquircle;
    } as;
} DBCVkSetObjectData;


typedef enum {
    DBCVK_STATE_NONE,
    DBCVK_STATE_FRAME,
    DBCVK_STATE_PASS,
} DBCVkStateStage;

typedef struct {
    DBCVkStateStage stateStage;
    Timestamp startTime, lastFrame;
    uint16_t passIndex, maxPasses;

    mat4 viewProjection;

    const DBCVkRenderSource* currentSource;

    DBCResourceHandle shader;
    DBCResourceHandle textures[DBCVK_MATERIAL_MAX_TEXTURES];
    DBCResourceHandle material;
    DBCResourceHandle mesh;
    uint32_t textureFlags;

    DBCVkSetGlobalData globalData;
    DBCVkBuffer globalRingBuffer;
    DBCUintMap globalRingOffsets;
    uint8_t* globalMapping;
    VkDescriptorSetLayout globalSetLayout;

    DBCVkSetPassData passData;
    DBCVkBuffer passRingBuffer;
    DBCUintMap passRingOffsets;
    uint8_t* passMapping;
    VkDescriptorSetLayout passSetLayout;

    VkDescriptorSetLayout dummySetLayout;
    DBCVkDescriptorSetArray* dummySets;
    //VkDescriptorSet dummySets[DBCVK_SHADER_MAX_DESCRIPTOR_SETS];
    //uint32_t dummyPoolID[DBCVK_SHADER_MAX_DESCRIPTOR_SETS];
} DBCVkState;

#define DBCVK_GLOBAL_RING_OFFSET_KEY(srcid, frame) ((((uint64_t)srcid) << 16) | ((uint64_t)frame))
#define DBCVK_PASS_RING_OFFSET_KEY(srcid, frame, pass) ((((uint64_t)pass) << 32) | (((uint64_t)srcid) << 16) | ((uint64_t)frame))

/** Initialize the bind state tracker
 *
 * @param system The render system
 * @param state  The state tracker
 * @return
 */
ErrorCode dbc_vkStateInit(DBCVkSystem* system, DBCVkState* state);

/** Destroy the bind state tracker */
void dbc_vkStateDeinit(DBCVkSystem* system, DBCVkState* state);

/** Begin rendering a frame to the chosen source. Must be outside a frame, and a render pass.
 * @param system The render system
 * @param state The state tracker
 * @param source The source to draw to
 * @return
 */
ErrorCode dbc_vkStateBeginFrame(DBCVkSystem* system, DBCVkState* state, const DBCVkRenderSource* source);

/** Begin a rendering pass on the chosen source. Must be within a frame.
 * @param system The render system
 * @param state The state tracker
 * @param source The source to draw to
 * @param drawTo The attachments to draw to
 * @return
 */
ErrorCode dbc_vkStateBeginPass(DBCVkSystem* system, DBCVkState* state, const DBCVkRenderSource* source, uint32_t drawTo);

/** End a render pass. Must be within a render pass.
 * @param system The render system
 * @param state The state tracker
 * @param source The source
 * @return
 */
ErrorCode dbc_vkStateEndPass(DBCVkSystem* system, DBCVkState* state, const DBCVkRenderSource* source);

/** End a frame. Must be within a frame, and outside a render pass.
 * @param system The render system
 * @param state The state tracker
 * @return
 */
ErrorCode dbc_vkStateEndFrame(DBCVkSystem* system, DBCVkState* state);

ErrorCode dbc_vkStateBindMaterial(DBCVkSystem* system, DBCVkState* state, const DBCVkRenderSource* source, DBCResourceHandle material);
ErrorCode dbc_vkStateBindFontTexture(DBCVkSystem* system, DBCVkState* state, const DBCVkRenderSource* source, DBCResourceHandle font);
ErrorCode dbc_vkStateBindMesh(DBCVkSystem* system, DBCVkState* state, const DBCVkRenderSource* source, DBCResourceHandle mesh);

/** Directly bind a mesh, bypassing all state tracking. Unsets the active mesh, meaning calling this
 * multiple times will _actually_ call the vulkan bind commands multiple times.
 *
 * @param system The render system
 * @param state The state tracker
 * @param source The source to bind to
 * @param mesh The mesh to bind
 * @return
 */
ErrorCode dbc_vkStateBindMeshDirect(DBCVkSystem* system, DBCVkState* state, const DBCVkRenderSource* source, const DBCVkMesh* mesh);

ErrorCode dbc_vkStateUpdateView(DBCVkSystem* system, DBCVkState* state, const mat4 view);
ErrorCode dbc_vkStateUpdateProjection(DBCVkSystem* system, DBCVkState* state, const mat4 projection);


#endif //DBC_VKSTATE_H
