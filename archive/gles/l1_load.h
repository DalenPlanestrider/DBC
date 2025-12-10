#ifndef DBC_GL_L1_LOAD_H
#define DBC_GL_L1_LOAD_H

#include <EGL/egl.h>
#include <EGL/eglext.h>

#ifndef EGL_PLATFORM_WAYLAND_KHR
    #define EGL_PLATFORM_WAYLAND_KHR 0x31D8
#endif
#ifndef EGL_PLATFORM_X11_KHR
    #define EGL_PLATFORM_X11_KHR 0x31D7
#endif
#ifndef EGL_PLATFORM_WIN32_KHR
    #define EGL_PLATFORM_WIN32_KHR 0x31D9
#endif
#ifndef EGL_PLATFORM_DEFAULT_KHR
    #define EGL_PLATFORM_DEFAULT_KHR 0x31DC
#endif

#include "dbc/render/renderapi.h"
#include "dbc/file.h"

typedef struct EGLLib {
    DBCLibrary lib;

    PFNEGLGETPROCADDRESSPROC eglGetProcAddress;
    PFNEGLGETDISPLAYPROC eglGetDisplay;
    PFNEGLINITIALIZEPROC eglInitialize;
    PFNEGLCHOOSECONFIGPROC eglChooseConfig;
    PFNEGLCREATECONTEXTPROC eglCreateContext;
    PFNEGLMAKECURRENTPROC eglMakeCurrent;
    PFNEGLSWAPBUFFERSPROC eglSwapBuffers;
    PFNEGLQUERYSTRINGPROC eglQueryString;
    PFNEGLGETPLATFORMDISPLAYPROC eglGetPlatformDisplay;
    PFNEGLGETERRORPROC eglGetError;
    PFNEGLDESTROYCONTEXTPROC eglDestroyContext;
    PFNEGLDESTROYSURFACEPROC eglDestroySurface;
    PFNEGLCREATEWINDOWSURFACEPROC eglCreateWindowSurface;
    PFNEGLBINDAPIPROC eglBindAPI;
    PFNEGLGETCONFIGATTRIBPROC eglGetConfigAttrib;
    PFNEGLQUERYSURFACEPROC eglQuerySurface;
    PFNEGLQUERYCONTEXTPROC eglQueryContext;
} EGLLib;

// Useful to disable these temporarily sometimes for tooling purposes
#if 1
#define eglGetProcAddress(...) egllib.eglGetProcAddress(__VA_ARGS__)
#define eglGetDisplay(...) egllib.eglGetDisplay(__VA_ARGS__)
#define eglInitialize(...) egllib.eglInitialize(__VA_ARGS__)
#define eglChooseConfig(...) egllib.eglChooseConfig(__VA_ARGS__)
#define eglCreateContext(...) egllib.eglCreateContext(__VA_ARGS__)
#define eglMakeCurrent(...) egllib.eglMakeCurrent(__VA_ARGS__)
#define eglSwapBuffers(...) egllib.eglSwapBuffers(__VA_ARGS__)
#define eglQueryString(...) egllib.eglQueryString(__VA_ARGS__)
#define eglGetPlatformDisplay(...) egllib.eglGetPlatformDisplay(__VA_ARGS__)
#define eglDestroyContext(...) egllib.eglDestroyContext(__VA_ARGS__)
#define eglDestroySurface(...) egllib.eglDestroySurface(__VA_ARGS__)
#define eglCreateWindowSurface(...) egllib.eglCreateWindowSurface(__VA_ARGS__)
#define eglBindAPI(...) egllib.eglBindAPI(__VA_ARGS__)
#define eglGetConfigAttrib(...) egllib.eglGetConfigAttrib(__VA_ARGS__)
#define eglGetError() egllib.eglGetError()
#define eglQuerySurface(...) egllib.eglQuerySurface(__VA_ARGS__)
#define eglQueryContext(...) egllib.eglQueryContext(__VA_ARGS__)
#endif

typedef struct EGLEnv {
    DBCOptWindow* currentWindow;
    EGLDisplay display;
    EGLConfig config;

    strview clientExtensions;
    strview displayExtensions;

    bool glesLoaded;
} EGLEnv;

struct DBCGLRenderer;
typedef struct DBCGLRenderer DBCGLRenderer;

struct DBCGLWindowScope;
typedef struct DBCGLWindowScope DBCGLWindowScope;

struct DBCGLRenderer {
    DBCRendererVtable base;
    DBCAllocator* alloc;
};

struct DBCGLWindowScope {
    EGLContext context;
    EGLSurface surface;
};


extern EGLLib egllib;
extern EGLEnv eglenv;

ErrorCode dbc_eglLoad(DBCRenderContext* nullable ctx);
ErrorCode dbc_eglInit(DBCOptWindow* window, DBCRenderContext* nullable ctx);
ErrorCode dbc_eglBind(DBCOptWindow* window, DBCRenderContext* nullable ctx);

const char* eglErrStr();


#endif //DBC_GL_L1_LOAD_H
