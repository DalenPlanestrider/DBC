#ifndef DBC_LIB_EGL_H
#define DBC_LIB_EGL_H

#include "dbc/core/core.h"
#include "dbc/system/file.h"

#if DBC_LIBRARY_EGL_PRESENT
//block 0
#include <EGL/egl.h>
#include <EGL/eglext.h>

#if !DBC_LIBRARY_EGL_STATIC
typedef void* (*PFN_eglGetProcAddress)(const char* name);
typedef EGLint (*PFN_eglGetError)();
typedef EGLDisplay (*PFN_eglGetDisplay)(NativeDisplayType native_display);
typedef EGLBoolean (*PFN_eglInitialize)(EGLDisplay display, EGLint* major, EGLint* minor);
typedef EGLBoolean (*PFN_eglChooseConfig)(EGLDisplay display, EGLint* const attrib_list, EGLConfig* configs, EGLint config_size, EGLint* num_config);
typedef EGLContext (*PFN_eglCreateContext)(EGLDisplay display, EGLConfig config, EGLContext share_context, EGLint const* attrib_list);
typedef EGLSurface (*PFN_eglCreateWindowSurface)(EGLDisplay display, EGLConfig config, NativeWindowType native_window, EGLint const* attrib_list);
typedef EGLBoolean (*PFN_eglMakeCurrent)(EGLDisplay display, EGLSurface draw, EGLSurface read, EGLContext context);
typedef EGLBoolean (*PFN_eglSwapInterval)(EGLDisplay display, EGLint interval);
typedef char const* (*PFN_eglQueryString)(EGLDisplay display, EGLint name);
typedef EGLBoolean (*PFN_eglSwapBuffers)(EGLDisplay dpy, EGLSurface surface);
typedef EGLBoolean (*PFN_eglBindAPI)(EGLenum api);
typedef EGLenum (*PFN_eglQueryAPI)();
typedef EGLBoolean (*PFN_eglQueryContext)(EGLDisplay display, EGLContext context, EGLint attribute, EGLint* value);
typedef EGLDisplay (*PFN_eglGetPlatformDisplayEXT)(EGLenum platform, void* native_display, const EGLAttrib* attrib_list);
typedef EGLSurface (*PFN_eglCreatePlatformWindowSurfaceEXT)(EGLDisplay display, EGLConfig config, void* native_window, const EGLint* attrib_list);

extern PFN_eglGetProcAddress __dbc_eglGetProcAddress;
extern PFN_eglGetError __dbc_eglGetError;
extern PFN_eglGetDisplay __dbc_eglGetDisplay;
extern PFN_eglInitialize __dbc_eglInitialize;
extern PFN_eglChooseConfig __dbc_eglChooseConfig;
extern PFN_eglCreateContext __dbc_eglCreateContext;
extern PFN_eglCreateWindowSurface __dbc_eglCreateWindowSurface;
extern PFN_eglMakeCurrent __dbc_eglMakeCurrent;
extern PFN_eglSwapInterval __dbc_eglSwapInterval;
extern PFN_eglQueryString __dbc_eglQueryString;
extern PFN_eglSwapBuffers __dbc_eglSwapBuffers;
extern PFN_eglBindAPI __dbc_eglBindAPI;
extern PFN_eglQueryAPI __dbc_eglQueryAPI;
extern PFN_eglQueryContext __dbc_eglQueryContext;
extern PFN_eglGetPlatformDisplayEXT __dbc_eglGetPlatformDisplayEXT;
extern PFN_eglCreatePlatformWindowSurfaceEXT __dbc_eglCreatePlatformWindowSurfaceEXT;

#define eglGetProcAddress(name) __dbc_eglGetProcAddress(name)
#define eglGetError() __dbc_eglGetError()
#define eglGetDisplay(native_display) __dbc_eglGetDisplay(native_display)
#define eglInitialize(display, major, minor) __dbc_eglInitialize(display, major, minor)
#define eglChooseConfig(display, attrib_list, configs, config_size, num_config) __dbc_eglChooseConfig(display, attrib_list, configs, config_size, num_config)
#define eglCreateContext(display, config, share_context, attrib_list) __dbc_eglCreateContext(display, config, share_context, attrib_list)
#define eglCreateWindowSurface(display, config, native_window, attrib_list) __dbc_eglCreateWindowSurface(display, config, native_window, attrib_list)
#define eglMakeCurrent(display, draw, read, context) __dbc_eglMakeCurrent(display, draw, read, context)
#define eglSwapInterval(display, interval) __dbc_eglSwapInterval(display, interval)
#define eglQueryString(display, name) __dbc_eglQueryString(display, name)
#define eglSwapBuffers(dpy, surface) __dbc_eglSwapBuffers(dpy, surface)
#define eglBindAPI(api) __dbc_eglBindAPI(api)
#define eglQueryAPI() __dbc_eglQueryAPI()
#define eglQueryContext(display, context, attribute, value) __dbc_eglQueryContext(display, context, attribute, value)
#define eglGetPlatformDisplayEXT(platform, native_display, attrib_list) __dbc_eglGetPlatformDisplayEXT(platform, native_display, attrib_list)
#define eglCreatePlatformWindowSurfaceEXT(display, config, native_window, attrib_list) __dbc_eglCreatePlatformWindowSurfaceEXT(display, config, native_window, attrib_list)

#endif //DBC_LIBRARY_EGL_STATIC
//end block 0

#endif //DBC_LIBRARY_EGL_PRESENT

ErrorCode dbc_libLoadEGL(DBCLoaderFunc nullable loadfunc);
void dbc_libUnloadEGL(void);
bool dbc_libIsLoadedEGL(void);
bool dbc_libIsAvailableEGL(void);
DBCLibrary* dbc_libGetRawEGL(void);

#endif //DBC_LIBRARY_EGL_H