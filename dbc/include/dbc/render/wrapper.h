#include "dbc/core/core.h"
#include "dbc/render/render.h"
#include "dbc/window/window.h"

// Note: if using this header from C++, you must be using C++20 or greater for
// the designated initializers

CPPGUARD

inline static ErrorCode dbc_cmdAck(DBCRenderSystem* system) {
    DBCRenderCommand cmd = {
        .type = DBC_CMD_ACK
    };

    return dbc_renderSystemSubmit(system, NULL, &cmd);
}

inline static ErrorCode dbc_cmdShaderCreate(DBCRenderSource* src, DBCShaderStage* stages, DBCResource* handleOut) {
    DBCCmdShaderCreate cmd = {
        .type = DBC_CMD_SHADER_CREATE,
    };

    for (size_t i = 0; i < DBC_MAX_SHADER_STAGES; i++) {
        if (stages[i].type == DBC_SHADER_STAGE_NONE) { break; }
        cmd.data.stages[i] = stages[i];
    }

    ErrorCode code = dbc_renderSystemSubmit(src->parent, src, &cmd);

    *handleOut = cmd.handleOut;
    return code;
}

inline static ErrorCode dbc_cmdMeshCreate(DBCRenderSource* src, DBCMeshData* data, DBCResource* handleOut) {
    DBCCmdMeshCreate cmd = {
        .type = DBC_CMD_MESH_CREATE,
        .data = *data,
    };

    ErrorCode code = dbc_renderSystemSubmit(src->parent, src, &cmd);

    *handleOut = cmd.handleOut;
    return code;
}

inline static ErrorCode dbc_cmdMeshDraw(DBCRenderSource* src, DBCResource meshHandle, DBCResource materialHandle) {
    DBCCmdMeshDraw cmd = {
        .type = DBC_CMD_MESH_DRAW,
        .mesh = meshHandle,
        .material = materialHandle
    };

    return dbc_renderSystemSubmit(src->parent, src, &cmd);
}

inline static ErrorCode dbc_cmdFrameBegin(DBCRenderSource* src) {
    DBCRenderCommand cmd = {
        .type = DBC_CMD_FRAME_BEGIN
    };

    return dbc_renderSystemSubmit(src->parent, src, &cmd);
}

inline static ErrorCode dbc_cmdFrameEnd(DBCRenderSource* src) {
    DBCRenderCommand cmd = {
        .type = DBC_CMD_FRAME_END
    };

    return dbc_renderSystemSubmit(src->parent, src, &cmd);
}

inline static ErrorCode dbc_cmd2DTextureCreate(DBCRenderSource* src, void* data, size_t width, size_t height, uint8_t channels, DBCResource* handleOut) {
    DBCCmdTextureCreate cmd = {
        .type = DBC_CMD_TEXTURE_CREATE,
        .data = {
            .channels = channels,
            .data = data,
            .dimension = 2,
            .width = width,
            .height = height
        }
    };

    ErrorCode code = dbc_renderSystemSubmit(src->parent, src, &cmd);
    *handleOut = cmd.handleOut;
    return code;
}

inline static ErrorCode dbc_cmdMaterialCreate(DBCRenderSource* src, DBCResource shaderHandle, DBCResource* texHandles, size_t texCount, DBCResource* handleOut) {
    if (texCount > DBC_MAX_MATERIAL_TEXTURES) {
        return ERR_ILLEGAL_PARAMS;
    }

    DBCCmdMaterialCreate cmd = {
        .type = DBC_CMD_MATERIAL_CREATE,
        .shader = shaderHandle
    };

    memcpy(cmd.textures, texHandles, sizeof(DBCResource) * texCount);

    ErrorCode code = dbc_renderSystemSubmit(src->parent, src, &cmd);
    *handleOut = cmd.handleOut;
    return code;
}

inline static ErrorCode dbc_cmdShaderDraw(DBCRenderSource* src, uint32_t vertCount, DBCResource material) {
    DBCCmdShaderDraw cmd = {
        .type = DBC_CMD_SHADER_DRAW,
        .vertexCount = vertCount,
        .material = material
    };

    return dbc_renderSystemSubmit(src->parent, src, &cmd);
}

inline static ErrorCode dbc_cmdProjectionSetOrtho(DBCRenderSource* src, mat4 projection) {
    DBCCmdSetProjection cmd = {
        .type = DBC_CMD_PROJECTION_SET,
        .projectionType = DBC_RENDER_PROJECTION_ORTHO
    };

    memcpy(cmd.transform, projection, sizeof(mat4));

    return dbc_renderSystemSubmit(src->parent, src, &cmd);
}

inline static ErrorCode dbc_cmdProjectionSetPerspective(DBCRenderSource* src, mat4 projection) {
    DBCCmdSetProjection cmd = {
        .type = DBC_CMD_PROJECTION_SET,
        .projectionType = DBC_RENDER_PROJECTION_PERSPECTIVE
    };

    memcpy(cmd.transform, projection, sizeof(mat4));

    return dbc_renderSystemSubmit(src->parent, src, &cmd);
}

inline static ErrorCode dbc_cmdViewSet(DBCRenderSource* src, mat4 view) {
    DBCCmdSetView cmd = {
        .type = DBC_CMD_VIEW_SET,
    };

    memcpy(cmd.transform, view, sizeof(mat4));

    return dbc_renderSystemSubmit(src->parent, src, &cmd);
}

inline static ErrorCode dbc_cmdMeshDrawmat4(DBCRenderSource* src, DBCResource meshHandle, DBCResource materialHandle, mat4 transform) {
    DBCCmdMeshDrawTransform cmd = {
        .type = DBC_CMD_MESH_DRAW_TRANSFORM,
        .mesh = meshHandle,
        .material = materialHandle,
    };

    memcpy(cmd.transform, transform, sizeof(mat4));

    return dbc_renderSystemSubmit(src->parent, src, &cmd);
}

inline static ErrorCode dbc_cmdUniformSet(DBCRenderSource* src, DBCResource material, void* data, size_t dataLen, strview uniformName) {
    DBCCmdUniformSet cmd = {
        .type = DBC_CMD_UNIFORM_SET,
        .material = material,
        .dataLen = dataLen,
        .data = data,
        .uniformName = uniformName
    };

    return dbc_renderSystemSubmit(src->parent, src, &cmd);
}

/*
inline static ErrorCode dbc_cmdDrawUISquircle(DBCOptWindow* window, const mat4 transform, float rounding, vec4 color, ResourceHandle texture) {
    DBCCmdDrawSquircle cmd = {
        .rounding = rounding,
        .texture = texture
    };

    memcpy(cmd.transform, transform, sizeof(cmd.transform));
    memcpy(cmd.color, color, sizeof(cmd.color));

    return dbc_renderSubmit(window, &cmd);
}
*/

inline static ErrorCode dbc_cmdRenderPassBegin(DBCRenderSource* src, DBCRenderSourceAttachments drawTo, DBCRenderSourceAttachments clear) {
    DBCCmdRenderPassBegin cmd = {
        .type = DBC_CMD_RENDER_PASS_BEGIN,
        .drawTo = drawTo,
        .clear = clear
    };

    return dbc_renderSystemSubmit(src->parent, src, &cmd);
}

inline static ErrorCode dbc_cmdRenderPassEnd(DBCRenderSource* src) {
    DBCRenderCommand cmd = {
        .type = DBC_CMD_RENDER_PASS_END
    };

    return dbc_renderSystemSubmit(src->parent, src , &cmd);
}

inline static ErrorCode dbc_cmdFetchWindowRenderSource(DBCRenderSystem* system, DBCWindow* window, DBCRenderSource** srcOut) {
    DBCCmdFetchWindowRenderSource cmd = {
        .type = DBC_CMD_FETCH_WINDOW_RENDERSOURCE,
        .window = window
    };

    ErrorCode code = dbc_renderSystemSubmit(system, NULL, &cmd);
    *srcOut = cmd.renderSource;
    return code;
}

inline static ErrorCode dbc_cmdDrawSquare(DBCRenderSource* src, float x, float y, float w, float h, DBCColor color) {
    DBCCmdDrawSquare cmd = {
        .type = DBC_CMD_DRAW_SQUARE,
        .x = x,
        .y = y,
        .w = w,
        .h = h,
        .color = color
    };

    return dbc_renderSystemSubmit(src->parent, src, &cmd);
}

inline static ErrorCode dbc_cmdDrawCube(DBCRenderSource* src, vec3 pos, float scale, DBCColor color) {

    DBCCmdDrawCube cmd = {
        .type = DBC_CMD_DRAW_CUBE,
        .color = color,
    };

    dbc_mat4Identity(cmd.transform);
    dbc_mat4TranslateInPlace(cmd.transform, pos);
    dbc_mat4ScaleInPlace(cmd.transform, (vec3){ scale, scale, scale });

    return dbc_renderSystemSubmit(src->parent, src, &cmd);
}

inline static ErrorCode dbc_cmdFontCreate(DBCRenderSource* src, strview file, DBCResource* fontOut) {
    DBCCmdCreateFontFile cmd = {
        .type = DBC_CMD_CREATE_FONT_FILE,
        .path = file,
    };

    ErrorCode code = dbc_renderSystemSubmit(src->parent, src, &cmd);
    *fontOut = cmd.handleOut;
    return code;
}

inline static ErrorCode dbc_cmdCreateText(DBCRenderSource* src, DBCResource* textOut) {
    DBCCmdCreateText cmd = {
        .type = DBC_CMD_CREATE_TEXT
    };

    ErrorCode code = dbc_renderSystemSubmit(src->parent, src, &cmd);
    if (code) {
        *textOut = DBC_INVALID_RESOURCE;
        return code;
    }

    *textOut = cmd.textOut;
    return code;
}

inline static ErrorCode dbc_cmdSetText(DBCRenderSource* src, DBCResource text, strview textStr) {
    DBCCmdSetText cmd = {
        .type = DBC_CMD_SET_TEXT,
        .text = text,
        .contents = textStr
    };

    return dbc_renderSystemSubmit(src->parent, src, &cmd);
}

inline static ErrorCode dbc_cmdGetText(DBCRenderSource* src, DBCResource text, strview* textOut) {
    DBCCmdGetText cmd = {
        .type = DBC_CMD_GET_TEXT,
        .text = text,
    };

    ErrorCode code = dbc_renderSystemSubmit(src->parent, src, &cmd);
    if (code) {
        memset(textOut, 0, sizeof(strview));
        return code;
    }

    *textOut = cmd.textOut;
    return code;
}

inline static ErrorCode dbc_cmdSetScissor(DBCRenderSource* src, vec4 rect) {
    DBCCmdSetScissor cmd = {
        .type = DBC_CMD_SET_SCISSOR,
    };

    dbc_vec4Dup(cmd.rect, rect);
    return dbc_renderSystemSubmit(src->parent, src, &cmd);
}

inline static ErrorCode dbc_cmdResourceDestroy(DBCRenderSource* src, DBCResource resource) {
    DBCCmdResourceDestroy cmd = {
        .type = DBC_CMD_RESOURCE_DESTROY,
        .resource = resource
    };

    return dbc_renderSystemSubmit(src->parent, src, &cmd);
}

CPPEND