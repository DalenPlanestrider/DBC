#include "dbc/lib/egl.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"

#if DBC_LIBRARY_EGL_STATIC

ErrorCode dbc_libLoadEGL(DBCLoaderFunc nullable loadfunc) { return ERR_SUCCESS; }
void dbc_libUnloadEGL(void) { /* NO OP */ }
bool dbc_libIsLoadedEGL(void) { return true; }
bool dbc_libIsAvailableEGL(void) { return true; }

#elif DBC_LIBRARY_EGL_PRESENT

static DBCLibrary libEGL;
static bool isLoaded = false;

static DBCLoaderFunc loader = dbc_librarySymbol;
#define load(name, namestr) if ((code = loader(libEGL, namestr, (void**)&__dbc_##name))) { goto fail; }
PFN_eglGetProcAddress __dbc_eglGetProcAddress = NULL;
PFN_eglGetError __dbc_eglGetError = NULL;
PFN_eglGetDisplay __dbc_eglGetDisplay = NULL;
PFN_eglInitialize __dbc_eglInitialize = NULL;
PFN_eglChooseConfig __dbc_eglChooseConfig = NULL;
PFN_eglCreateContext __dbc_eglCreateContext = NULL;
PFN_eglCreateWindowSurface __dbc_eglCreateWindowSurface = NULL;
PFN_eglMakeCurrent __dbc_eglMakeCurrent = NULL;
PFN_eglSwapInterval __dbc_eglSwapInterval = NULL;
PFN_eglQueryString __dbc_eglQueryString = NULL;
PFN_eglSwapBuffers __dbc_eglSwapBuffers = NULL;
PFN_eglBindAPI __dbc_eglBindAPI = NULL;
PFN_eglQueryAPI __dbc_eglQueryAPI = NULL;
PFN_eglQueryContext __dbc_eglQueryContext = NULL;
PFN_eglGetPlatformDisplayEXT __dbc_eglGetPlatformDisplayEXT = NULL;
PFN_eglCreatePlatformWindowSurfaceEXT __dbc_eglCreatePlatformWindowSurfaceEXT = NULL;


static ErrorCode loadBlock0(void) {
    ErrorCode code = ERR_SUCCESS;
    load(eglGetProcAddress, "eglGetProcAddress")
    load(eglGetError, "eglGetError")
    load(eglGetDisplay, "eglGetDisplay")
    load(eglInitialize, "eglInitialize")
    load(eglChooseConfig, "eglChooseConfig")
    load(eglCreateContext, "eglCreateContext")
    load(eglCreateWindowSurface, "eglCreateWindowSurface")
    load(eglMakeCurrent, "eglMakeCurrent")
    load(eglSwapInterval, "eglSwapInterval")
    load(eglQueryString, "eglQueryString")
    load(eglSwapBuffers, "eglSwapBuffers")
    load(eglBindAPI, "eglBindAPI")
    load(eglQueryAPI, "eglQueryAPI")
    load(eglQueryContext, "eglQueryContext")
    load(eglGetPlatformDisplayEXT, "eglGetPlatformDisplayEXT")
    load(eglCreatePlatformWindowSurfaceEXT, "eglCreatePlatformWindowSurfaceEXT")

fail:
    return code;
}

ErrorCode dbc_libLoadEGL(DBCLoaderFunc nullable loadfunc) {
    if (isLoaded) { return ERR_SUCCESS; }
    if (loadfunc) { loader = loadfunc; } else { loader = dbc_librarySymbol; }

    ErrorCode code = ERR_SUCCESS;
    strbuf path = dbc_strbufStack(4096);

    try(dbc_libraryLocate("libEGL.so", &path)) {
        goto end;
    }

    try(dbc_libraryOpen(dbc_strviewFrom(&path), NULL, &libEGL)) {
        goto end;
    }

    try(loadBlock0()) { goto end; }

end:
    if (code) {
        DBC_TRACE("Loader reports that EGL failed to load: {code}", code);
        dbc_libraryClose(libEGL);
        libEGL = NULL;
        return code;
    }

    isLoaded = true;
    return code;
}

void dbc_libUnloadEGL(void) {
    if (isLoaded) {
        dbc_libraryClose(libEGL);
        isLoaded = false;
        libEGL = NULL;
    }
}

bool dbc_libIsLoadedEGL(void) { return isLoaded; }

bool dbc_libIsAvailableEGL(void) {
    strbuf path = dbc_strbufStack(4096);

    ErrorCode code;
    try(dbc_libraryLocate("libEGL.so", &path)) { return false; }

    return true;
}

#else

ErrorCode dbc_libLoadEGL(DBCLoaderFunc nullable loadfunc) { return ERR_COMPILED_WITHOUT_SUPPORT; }
void dbc_libUnloadEGL(void) { /* NO OP */ }
bool dbc_libIsLoadedEGL(void) { return false; }
bool dbc_libIsAvailableEGL(void) { return false; }

#endif