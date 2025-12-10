#include "dbc/platform/linux/lib/xcb_ewmh.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"

#if DBC_LIBRARY_XCB_EWMH_STATIC

ErrorCode dbc_libLoadXCB_EWMH(void) { return ERR_SUCCESS; }
void dbc_libUnloadXCB_EWMH(void) { /* NO OP */ }
bool dbc_libIsLoadedXCB_EWMH(void) { return true; }
bool dbc_libIsAvailableXCB_EWMH(void) { return true; }

#elif DBC_LIBRARY_XCB_EWMH_PRESENT

static DBCLibrary libXCB_EWMH;
static bool isLoaded = false;

static DBCLoaderFunc loader = dbc_librarySymbol;
#define load(name, namestr) if ((code = loader(libXCB_EWMH, namestr, (void**)&__dbc_##name))) { goto fail; }
PFN_xcb_ewmh_init_atoms __dbc_xcb_ewmh_init_atoms = NULL;
PFN_xcb_ewmh_init_atoms_replies __dbc_xcb_ewmh_init_atoms_replies = NULL;
PFN_xcb_ewmh_set_wm_name __dbc_xcb_ewmh_set_wm_name = NULL;


static ErrorCode loadBlock0(void) {
    ErrorCode code = ERR_SUCCESS;
    load(xcb_ewmh_init_atoms, "xcb_ewmh_init_atoms")
    load(xcb_ewmh_init_atoms_replies, "xcb_ewmh_init_atoms_replies")
    load(xcb_ewmh_set_wm_name, "xcb_ewmh_set_wm_name")

fail:
    return code;
}

ErrorCode dbc_libLoadXCB_EWMH(void) {
    if (isLoaded) { return ERR_SUCCESS; }

    ErrorCode code = ERR_SUCCESS;
    strbuf path = dbc_strbufStack(4096);

    try(dbc_libraryLocate("libxcb-ewmh.so", &path)) {
        goto end;
    }

    try(dbc_libraryOpen(dbc_strviewFrom(&path), NULL, &libXCB_EWMH)) {
        goto end;
    }

    try(loadBlock0()) { goto end; }

end:
    if (code) {
        DBC_TRACE("Loader reports that XCB_EWMH failed to load: {code}", code);
        dbc_libraryClose(libXCB_EWMH);
        libXCB_EWMH = NULL;
        return code;
    }

    isLoaded = true;
    return code;
}

void dbc_libUnloadXCB_EWMH(void) {
    if (isLoaded) {
        dbc_libraryClose(libXCB_EWMH);
        isLoaded = false;
        libXCB_EWMH = NULL;
    }
}

bool dbc_libIsLoadedXCB_EWMH(void) { return isLoaded; }

bool dbc_libIsAvailableXCB_EWMH(void) {
    strbuf path = dbc_strbufStack(4096);

    ErrorCode code;
    try(dbc_libraryLocate("libxcb-ewmh.so", &path)) { return false; }

    return true;
}

#else

ErrorCode dbc_libLoadXCB_EWMH(void) { return ERR_COMPILED_WITHOUT_SUPPORT; }
void dbc_libUnloadXCB_EWMH(void) { /* NO OP */ }
bool dbc_libIsLoadedXCB_EWMH(void) { return false; }
bool dbc_libIsAvailableXCB_EWMH(void) { return false; }

#endif