#include "dbc/render/gles/l1_load.h"
#include "dbc/render/gles/glad.h"
#include "dbc/log.h"

#if DBC_ENABLE_WAYLAND
#include "dbc/platform/linux/wayland/wayland.h"
#endif

#if DBC_ENABLE_XCB
#include "dbc/platform/linux/xcb.h"
#endif

EGLEnv eglenv;
EGLLib egllib;

#define loadEGLSym(name) if ((code = dbc_librarySymbol(egllib.lib, #name, (void**)&egllib.name))) { code = ERR_BAD_ENVIRON; goto glfail; }

ErrorCode dbc_eglLoad(DBCRenderContext* nullable ctx) {
    ErrorCode code;
    strbuf path = dbc_strbufStack(4096);

    DBCGLWindowScope* scope = NULL;

    bool displayPopup = ctx ? ctx->displayErrorPopups : false;

    if ((code = dbc_libraryLocate("libEGL.so", &path))) {
        if (code == ERR_FILE_NOT_FOUND && displayPopup) {
            dbc_errorPopup("EGL linux driver not found. You likely need a package like libegl-[something]");
        }
        return code;
    }

    if ((code = dbc_libraryOpen(path.data, NULL, &egllib.lib))) {
        return code;
    }

    loadEGLSym(eglGetProcAddress);
    loadEGLSym(eglGetDisplay);
    loadEGLSym(eglInitialize);
    loadEGLSym(eglChooseConfig);
    loadEGLSym(eglCreateContext);
    loadEGLSym(eglMakeCurrent);
    loadEGLSym(eglSwapBuffers);
    loadEGLSym(eglQueryString);
    loadEGLSym(eglGetPlatformDisplay);
    loadEGLSym(eglGetError);
    loadEGLSym(eglCreateWindowSurface);
    loadEGLSym(eglBindAPI);
    loadEGLSym(eglGetConfigAttrib);
    loadEGLSym(eglQuerySurface);
    loadEGLSym(eglQueryContext);

    return ERR_SUCCESS;

glfail:
    dbc_libraryClose(egllib.lib);
    memset(&egllib, 0, sizeof(egllib));
    return code;
}

ErrorCode dbc_eglInit(DBCOptWindow* window, DBCRenderContext* nullable ctx) {
    EGLenum platform = 0;
    void* nativeDisplay = NULL;

    switch(window->backend) {
        #if DBC_ENABLE_WAYLAND
        case DBC_WIN_BACKEND_WAYLAND:
            platform = EGL_PLATFORM_WAYLAND_KHR;
            nativeDisplay = (void*)wlenv.dpy;
            break;
        #endif

        #if DBC_ENABLE_XCB
        case DBC_WIN_BACKEND_XCB:
            platform = EGL_PLATFORM_XCB_EXT;
            nativeDisplay = (void*)xcb.conn;
            break;
        #endif

        default:
            return ERR_NOT_SUPPORTED;
    }

    const char* err = NULL;
    eglenv.display = eglGetPlatformDisplay(platform, nativeDisplay, NULL);
    if (eglenv.display == EGL_NO_DISPLAY) {
        err = eglErrStr();
        DBC_ERROR("EGL error: {char*}", err);
        return ERR_BAD_ENVIRON;
    }

    if ((err = eglErrStr())) { DBC_WARN("EGL error: {char*}", err); }

    EGLint major, minor;
    if (!eglInitialize(eglenv.display, &major, &minor)) {
        err = eglErrStr();
        DBC_ERROR("EGL error: {char*}", err);
        return ERR_BAD_ENVIRON;
    }

    if ((err = eglErrStr())) { DBC_WARN("EGL error: {char*}", err); }

    eglenv.clientExtensions = dbc_strviewFromCstr(eglQueryString(EGL_NO_DISPLAY, EGL_EXTENSIONS));
    eglenv.displayExtensions = dbc_strviewFromCstr(eglQueryString(eglenv.display, EGL_EXTENSIONS));

    DBC_VERBOSE("EGL client extensions: {strview}", eglenv.clientExtensions);
    DBC_VERBOSE("EGL display extensions: {strview}", eglenv.displayExtensions);

    if (!eglBindAPI(EGL_OPENGL_ES_API)) {
        err = eglErrStr();
        DBC_ERROR("EGL error: {char*}", err);
        return ERR_BAD_ENVIRON;
    }

    if ((err = eglErrStr())) { DBC_WARN("EGL error: {char*}", err);  }

    return ERR_SUCCESS;
}

ErrorCode dbc_eglBind(DBCOptWindow* window, DBCRenderContext* nullable ctx) {
    DBCGLWindowScope* scope = dbc_alloc(window->allocator, sizeof(DBCGLWindowScope));
    if (!scope) { return ERR_ALLOC_FAIL; }

    memset(scope, 0, sizeof(*scope));

    const char* err = NULL;

    EGLint contextConfigAttribs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24,
        EGL_NONE
    };

    EGLint numConfigs;
    if (!eglChooseConfig(eglenv.display, contextConfigAttribs, &eglenv.config, 1, &numConfigs)) {
        err = eglErrStr();
        DBC_ERROR("EGL error: {char*}", err);
        dbc_free(window->allocator, scope);
        return ERR_BAD_ENVIRON;
    }

    if ((err = eglErrStr())) { DBC_WARN("EGL error: {char*}", err); }

    if (numConfigs == 0) {
        DBC_ERROR("EGL failed to find suitable config");
        return ERR_BAD_ENVIRON;
    }

    EGLint value;

    eglGetConfigAttrib(eglenv.display, eglenv.config, EGL_RENDERABLE_TYPE, &value);
    DBC_INFO("EGL_RENDERABLE_TYPE: {int32_t:x}", value);

    eglGetConfigAttrib(eglenv.display, eglenv.config, EGL_SURFACE_TYPE, &value);
    DBC_INFO("EGL_SURFACE_TYPE: {int32_t:x}", value);

    EGLint contextAttribs[] = {
        EGL_CONTEXT_CLIENT_VERSION, 3,
        EGL_NONE
    };

    if ((scope->context = eglCreateContext(eglenv.display, eglenv.config, EGL_NO_CONTEXT, contextAttribs)) == EGL_NO_CONTEXT) {
        err = eglErrStr();
        DBC_ERROR("EGL error: {char*}", err);
        dbc_free(window->allocator, scope);
        return ERR_BAD_ENVIRON;
    }

    if ((err = eglErrStr())) { DBC_WARN("EGL error: {char*}", err); }

    eglQueryContext(eglenv.display, scope->context, EGL_CONTEXT_CLIENT_VERSION, &value);
    DBC_INFO("EGL context version: {int32_t}", value);

    EGLNativeWindowType nativeWin;

    switch(window->backend) {
        #if DBC_ENABLE_WAYLAND
        case DBC_WIN_BACKEND_WAYLAND: nativeWin = (EGLNativeWindowType)((WLWindow*)window)->surf; break;
        #endif

        #if DBC_ENABLE_XCB
        case DBC_WIN_BACKEND_XCB: nativeWin = (EGLNativeWindowType)((XCBWin*)window)->window; break;
        #endif

        default:
            dbc_free(window->allocator, scope);
            return ERR_NOT_SUPPORTED;
    }


    if ((scope->surface = eglCreateWindowSurface(eglenv.display, eglenv.config, nativeWin, NULL)) == EGL_NO_SURFACE) {
        err = eglErrStr();
        DBC_ERROR("EGL error: {char*}", err);
        eglDestroyContext(eglenv.display, scope->context);
        dbc_free(window->allocator, scope);
        return ERR_BAD_ENVIRON;
    }

    if ((err = eglErrStr())) { DBC_WARN("EGL error: {char*}", err); }


    eglQuerySurface(eglenv.display, scope->surface, EGL_WIDTH, &value);
    DBC_INFO("Surface width: {int32_t}", value);
    eglQuerySurface(eglenv.display, scope->surface, EGL_HEIGHT, &value);
    DBC_INFO("Surface height: {int32_t}", value);


    if (!eglMakeCurrent(eglenv.display, scope->surface, scope->surface, scope->context)) {
        err = eglErrStr();
        DBC_ERROR("EGL error: {char*}", err);
        eglDestroySurface(eglenv.display, scope->surface);
        eglDestroyContext(eglenv.display, scope->context);
        dbc_free(window->allocator, scope);
        return ERR_BAD_ENVIRON;
    }

    if ((err = eglErrStr())) { DBC_WARN("EGL error: {char*}", err); }

    if (!eglenv.glesLoaded) {
        if (!gladLoadGLES3Loader((GLADloadproc)egllib.eglGetProcAddress)) {
            dbc_free(window->allocator, scope);
            return ERR_BAD_ENVIRON;
        }

        eglenv.glesLoaded = true;
    }

    window->scope = scope;
    return ERR_SUCCESS;
}

const char* eglErrStr() {
    switch (eglGetError()) {
        case EGL_SUCCESS: return NULL;
        case EGL_NOT_INITIALIZED: return "EGL_NOT_INITIALIZED";
        case EGL_BAD_ACCESS: return "EGL_BAD_ACCESS";
        case EGL_BAD_ALLOC: return "EGL_BAD_ALLOC";
        case EGL_BAD_ATTRIBUTE: return "EGL_BAD_ATTRIBUTE";
        case EGL_BAD_CONTEXT: return "EGL_BAD_CONTEXT";
        case EGL_BAD_CONFIG: return "EGL_BAD_CONFIG";
        case EGL_BAD_CURRENT_SURFACE: return "EGL_BAD_CURRENT_SURFACE";
        case EGL_BAD_DISPLAY: return "EGL_BAD_DISPLAY";
        case EGL_BAD_SURFACE: return "EGL_BAD_SURFACE";
        case EGL_BAD_MATCH: return "EGL_BAD_MATCH";
        case EGL_BAD_PARAMETER: return "EGL_BAD_PARAMETER";
        case EGL_BAD_NATIVE_PIXMAP: return "EGL_BAD_NATIVE_PIXMAP";
        case EGL_BAD_NATIVE_WINDOW: return "EGL_BAD_NATIVE_WINDOW";
        case EGL_CONTEXT_LOST: return "EGL_CONTEXT_LOST";
        default: return "UNKNOWN EGL ERROR";
    }
}
