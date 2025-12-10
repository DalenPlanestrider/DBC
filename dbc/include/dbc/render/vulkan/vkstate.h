#ifndef DBC_VKSTATE_H
#define DBC_VKSTATE_H

#include "dbc/render/vulkan/vkcore.h"

typedef enum {
    DBCVK_FRAME_STATE_NONE,
    DBCVK_FRAME_STATE_FRAME,
    DBCVK_FRAME_STATE_PASS,
} DBCVkFrameState;

struct DBCVkState {
    DBCVkSystem* system;

    DBCVkRenderSource* currentSource;
    DBCVkFrameState frameState;
};

ErrorCode dbc_vkStateCreate(DBCVkSystem* system, DBCVkState** stateOut);
void dbc_vkStateDestroy(DBCVkState* state);

ErrorCode dbc_vkStateBeginFrame(DBCVkState* state, DBCVkRenderSource* source);
ErrorCode dbc_vkStateEndFrame(DBCVkState* state, DBCVkRenderSource* source);

ErrorCode dbc_vkStateBeginPass(DBCVkState* state, DBCVkRenderSource* source, uint32_t drawTo, uint32_t clear);
ErrorCode dbc_vkStateEndPass(DBCVkState* state, DBCVkRenderSource* source);

ErrorCode dbc_vkStateBindMaterial(DBCVkState* state, DBCResource material);

#endif //DBC_VKSTATE_H
