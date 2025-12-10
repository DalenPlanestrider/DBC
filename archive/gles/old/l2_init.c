#include "dbc/render/gles/l2_init.h"
#include "dbc/render/gles/l1_load.h"
#include "dbc/render/gles/glad.h"


static ErrorCode __dbc_makeWindowCurrent(DBCOptWindow* window) {
    if (eglenv.currentWindow != window) {
        DBCGLWindowScope* scope = (DBCGLWindowScope*)window->scope;

        if (!eglMakeCurrent(eglenv.display, scope->surface, scope->surface, scope->context)) {
            return ERR_LIBRARY_CALL_FAIL;
        }

        eglenv.currentWindow = window;
    }

    return ERR_SUCCESS;
}

static bool __dbc_glesExtensionSupported(const char* extension) {
    GLint numExtensions;
    glGetIntegerv(GL_NUM_EXTENSIONS, &numExtensions);

    for(GLint i = 0; i < numExtensions; i++) {
        const GLubyte* extensionString = glGetStringi(GL_EXTENSIONS, i);
        if (dbc_strequalCToC(extension, (const char*)extensionString)) {
            return true;
        }
    }

    return false;
}


ErrorCode dbc_glesMethodInit(DBCRendererVtable* self, DBCOptWindow* window, DBCRenderContext* nullable ctx) {
    ErrorCode code;

    if ((code = dbc_eglLoad(ctx))) {
        return code;
    }

    if ((code = dbc_eglInit(window, ctx))) {
        return code;
    }

    if ((code = dbc_eglBind(window, ctx))) {
        return code;
    }


    return ERR_SUCCESS;
}



void dbc_glesMethodDeinit(DBCRendererVtable* self) {
    // TODO: unbind all windows

    dbc_libraryClose(egllib.lib);
    memset(&egllib, 0, sizeof(egllib));
}

ErrorCode dbc_glesMethodBind(DBCRendererVtable* self, DBCOptWindow* window) {
    ErrorCode code;
    const char* requiredExtension = NULL;

    switch(window->backend) {
        case DBC_WIN_BACKEND_WAYLAND: requiredExtension = "EGL_KHR_platform_wayland"; break;
        case DBC_WIN_BACKEND_XCB: requiredExtension = "EGL_EXT_platform_xcb"; break;
        case DBC_WIN_BACKEND_X11: requiredExtension = "EGL_KHR_platform_x11"; break;
        default:
            break;
    }

    if (requiredExtension == NULL || !dbc_strviewContains(&eglenv.clientExtensions, requiredExtension)) {
        return ERR_NOT_SUPPORTED;
    }

    if (!window->scope && ((code = dbc_eglBind(window, NULL)))) {
        return code;
    }

    if ((code = __dbc_makeWindowCurrent(window))) {
        return code;
    }

    glViewport(0, 0, window->width, window->height);

    return ERR_SUCCESS;
}

ErrorCode dbc_glesMethodUnbind(DBCRendererVtable* self, DBCOptWindow* window) {
    PARAM_CHECK(window, return ERR_ILLEGAL_PARAMS; );

    if (!window->scope) { return ERR_INVALID_STATE; }

    DBCGLWindowScope* scope = (DBCGLWindowScope*)window->scope;

    if (scope->surface) {
        eglDestroySurface(eglenv.display, scope->context);
    }

    if (scope->context) {
        eglDestroyContext(eglenv.display, scope->context);
    }

    dbc_free(window->allocator, scope);
    window->scope = NULL;

    return ERR_SUCCESS;
}

ErrorCode dbc_glesCreateSPIRVShader(DBCRendererVtable* self, DBCCmdSpirvShaderCreate* cmd) {
    return ERR_NOT_SUPPORTED;
}

ResourceHandle dbc_glesCreateMesh(DBCRendererVtable* self, DBCCmdMeshCreate* cmd) {
    return ERR_NOT_IMPLEMENTED;
}

ErrorCode dbc_glesMethodSubmit(DBCRendererVtable* self, DBCOptWindow* window, DBCRenderCommand* cmd) {
    PARAM_CHECK(window && cmd, return ERR_ILLEGAL_PARAMS; );

    if (!window->valid) { return ERR_OPT_INVALID; }
    if (!window->scope) { return ERR_INVALID_STATE; }

    DBCGLWindowScope* scope = (DBCGLWindowScope*)window->scope;

    ErrorCode code;
    if ((code = __dbc_makeWindowCurrent(window))) {
        return code;
    }

    switch(cmd->type) {
        case DBC_CMD_ACK:
            return ERR_SUCCESS;
        case DBC_CMD_FRAME_BEGIN:
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            break;
        case DBC_CMD_FRAME_END:
            eglSwapBuffers(eglenv.display, scope->surface);
            break;
        default:
            return ERR_COMMAND_UNKNOWN;
    }

    return ERR_UNREACHABLE;
}

ErrorCode dbc_glesMethodWinResize(DBCRendererVtable* self, DBCOptWindow* window) {
    ErrorCode code;

    if ((code = __dbc_makeWindowCurrent(window))) {
        return code;
    }

    glViewport(0, 0, window->width, window->height);
    return ERR_SUCCESS;
}



DBCRendererVtable* dbc_glesInit(DBCAllocator* alloc) {
    DBCGLRenderer* renderer = dbc_alloc(alloc, sizeof(DBCGLRenderer));
    if (!renderer) { return NULL; }

    *renderer = (DBCGLRenderer){
        .base = {
            .init = dbc_glesMethodInit,
            .deinit = dbc_glesMethodDeinit,
            .bind = dbc_glesMethodBind,
            .unbind = dbc_glesMethodUnbind,
            .submit = dbc_glesMethodSubmit,
            .winResize = dbc_glesMethodWinResize
        },
        .alloc = alloc
    };

    return (DBCRendererVtable*)renderer;
}