#include "dbc/render/vulkan/vkcore.h"
#include "dbc/render/vulkan/vklog.h"
#include "dbc/render/vulkan/vksystem.h"
#include "dbc/render/render.h"
#include "dbc/render/vulkan/vkrendertarget.h"
#include "dbc/render/vulkan/vkrendersource.h"
#include "dbc/render/vulkan/vkresource.h"
#include "dbc/render/vulkan/vkresourceman.h"
#include "dbc/render/vulkan/vkstate.h"

static ErrorCode cmdGetWindowSource(DBCVkSystem* self, DBCCmdFetchWindowRenderSource* cmd) {
    for (size_t i = 0; i < self->renderTargetCount; i++) {
        const DBCVkRenderTarget* rt = &self->renderTargets[i];

        if (rt->type == DBC_RENDERTARGET_TYPE_WINDOW && rt->as.windowData.window == cmd->window) {
            DBCVkRenderSource* src = &self->renderSources[rt->source];
            cmd->renderSource = (DBCRenderSource*)src;
            return ERR_SUCCESS;
        }
    }

    return ERR_NO_MATCH;
}

static ErrorCode cmdBeginFrame(DBCVkSystem* self, DBCVkRenderSource* src) {
    return dbc_vkStateBeginFrame(self->state, src);
}

static ErrorCode cmdEndFrame(DBCVkSystem* self, DBCVkRenderSource* src) {
    return dbc_vkStateEndFrame(self->state, src);
}

static ErrorCode cmdPassBegin(DBCVkSystem* self, DBCVkRenderSource* src, DBCCmdRenderPassBegin* cmd) {
    return dbc_vkStateBeginPass(self->state, src, cmd->drawTo, cmd->clear);
}

static ErrorCode cmdPassEnd(DBCVkSystem* self, DBCVkRenderSource* src) {
    return dbc_vkStateEndPass(self->state, src);
}

static ErrorCode cmdShaderCreate(DBCVkSystem* self, DBCCmdShaderCreate* cmd) {
    DBCVkResourceCreateInfo createInfo = {
        .type = DBC_RESOURCE_TYPE_SHADER,
        .data.shader = cmd
    };

    DBCVkResource* resource = dbc_vkResourceCreate(self->resources, &createInfo);

    if (!resource) {
        return ERR_ALLOC_FAIL;
    }

    cmd->handleOut = resource->handle;
    return ERR_SUCCESS;
}

ErrorCode dbc_vkSystemSubmit(DBCVkRenderSource* s, DBCRenderSource* src, DBCRenderCommand* cmd) {
    DBCVkSystem* self = (DBCVkSystem*)s;
    DBCVkRenderSource* vksrc = (DBCVkRenderSource*)src;

    switch (cmd->type) {
        case DBC_CMD_FETCH_WINDOW_RENDERSOURCE: return cmdGetWindowSource(self, (DBCCmdFetchWindowRenderSource*)cmd);
        case DBC_CMD_FRAME_BEGIN: return cmdBeginFrame(self, vksrc);
        case DBC_CMD_FRAME_END: return cmdEndFrame(self, vksrc);
        case DBC_CMD_RENDER_PASS_BEGIN: return cmdPassBegin(self, vksrc, (DBCCmdRenderPassBegin*)cmd);
        case DBC_CMD_RENDER_PASS_END: return cmdPassEnd(self, vksrc);
        case DBC_CMD_SHADER_CREATE: return cmdShaderCreate(self, (DBCCmdShaderCreate*)cmd);
        default:
            VK_ERROR(self, "Command type {uint32_t} not recognized", cmd->type);
            return ERR_NOT_SUPPORTED;
            break;
    }
}