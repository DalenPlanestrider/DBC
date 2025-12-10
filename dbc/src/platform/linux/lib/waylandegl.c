#include "dbc/platform/linux/lib/waylandegl.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"

#if DBC_LIBRARY_WAYLANDEGL_STATIC

ErrorCode dbc_libLoadWaylandEGL(void) { return ERR_SUCCESS; }
void dbc_libUnloadWaylandEGL(void) { /* NO OP */ }
bool dbc_libIsLoadedWaylandEGL(void) { return true; }
bool dbc_libIsAvailableWaylandEGL(void) { return true; }

#elif DBC_LIBRARY_WAYLANDEGL_PRESENT

static DBCLibrary libWaylandEGL;
static bool isLoaded = false;

static DBCLoaderFunc loader = dbc_librarySymbol;
#define load(name, namestr) if ((code = loader(libWaylandEGL, namestr, (void**)&__dbc_##name))) { goto fail; }
PFN_wl_egl_window_create __dbc_wl_egl_window_create = NULL;
PFN_wl_egl_window_resize __dbc_wl_egl_window_resize = NULL;
PFN_wl_egl_window_destroy __dbc_wl_egl_window_destroy = NULL;
PFN_wl_egl_window_get_attached_size __dbc_wl_egl_window_get_attached_size = NULL;


static ErrorCode loadBlock0(void) {
    ErrorCode code = ERR_SUCCESS;
    load(wl_egl_window_create, "wl_egl_window_create")
    load(wl_egl_window_resize, "wl_egl_window_resize")
    load(wl_egl_window_destroy, "wl_egl_window_destroy")
    load(wl_egl_window_get_attached_size, "wl_egl_window_get_attached_size")

fail:
    return code;
}

ErrorCode dbc_libLoadWaylandEGL(void) {
    if (isLoaded) { return ERR_SUCCESS; }

    ErrorCode code = ERR_SUCCESS;
    strbuf path = dbc_strbufStack(4096);

    try(dbc_libraryLocate("libwayland-egl.so", &path)) {
        goto end;
    }

    try(dbc_libraryOpen(dbc_strviewFrom(&path), NULL, &libWaylandEGL)) {
        goto end;
    }

    try(loadBlock0()) { goto end; }

end:
    if (code) {
        DBC_TRACE("Loader reports that WaylandEGL failed to load: {code}", code);
        dbc_libraryClose(libWaylandEGL);
        libWaylandEGL = NULL;
        return code;
    }

    isLoaded = true;
    return code;
}

void dbc_libUnloadWaylandEGL(void) {
    if (isLoaded) {
        dbc_libraryClose(libWaylandEGL);
        isLoaded = false;
        libWaylandEGL = NULL;
    }
}

bool dbc_libIsLoadedWaylandEGL(void) { return isLoaded; }

bool dbc_libIsAvailableWaylandEGL(void) {
    strbuf path = dbc_strbufStack(4096);

    ErrorCode code;
    try(dbc_libraryLocate("libwayland-egl.so", &path)) { return false; }

    return true;
}

#else

ErrorCode dbc_libLoadWaylandEGL(void) { return ERR_COMPILED_WITHOUT_SUPPORT; }
void dbc_libUnloadWaylandEGL(void) { /* NO OP */ }
bool dbc_libIsLoadedWaylandEGL(void) { return false; }
bool dbc_libIsAvailableWaylandEGL(void) { return false; }

#endif