#include "dbc/platform/linux/lib/xcb.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"

#if DBC_LIBRARY_XCB_STATIC

ErrorCode dbc_libLoadXCB(void) { return ERR_SUCCESS; }
void dbc_libUnloadXCB(void) { /* NO OP */ }
bool dbc_libIsLoadedXCB(void) { return true; }
bool dbc_libIsAvailableXCB(void) { return true; }

#elif DBC_LIBRARY_XCB_PRESENT

static DBCLibrary libXCB;
static bool isLoaded = false;

static DBCLoaderFunc loader = dbc_librarySymbol;
#define load(name, namestr) if ((code = loader(libXCB, namestr, (void**)&__dbc_##name))) { goto fail; }
PFN_xcb_connect __dbc_xcb_connect = NULL;
PFN_xcb_connection_has_error __dbc_xcb_connection_has_error = NULL;
PFN_xcb_disconnect __dbc_xcb_disconnect = NULL;
PFN_xcb_get_setup __dbc_xcb_get_setup = NULL;
PFN_xcb_setup_roots_iterator __dbc_xcb_setup_roots_iterator = NULL;
PFN_xcb_screen_next __dbc_xcb_screen_next = NULL;
PFN_xcb_generate_id __dbc_xcb_generate_id = NULL;
PFN_xcb_create_window __dbc_xcb_create_window = NULL;
PFN_xcb_map_window __dbc_xcb_map_window = NULL;
PFN_xcb_flush __dbc_xcb_flush = NULL;
PFN_xcb_unmap_window __dbc_xcb_unmap_window = NULL;
PFN_xcb_destroy_window __dbc_xcb_destroy_window = NULL;
PFN_xcb_poll_for_event __dbc_xcb_poll_for_event = NULL;
PFN_xcb_intern_atom __dbc_xcb_intern_atom = NULL;
PFN_xcb_intern_atom_reply __dbc_xcb_intern_atom_reply = NULL;
PFN_xcb_change_property __dbc_xcb_change_property = NULL;
PFN_xcb_get_geometry __dbc_xcb_get_geometry = NULL;
PFN_xcb_get_geometry_reply __dbc_xcb_get_geometry_reply = NULL;
PFN_xcb_destroy_window_checked __dbc_xcb_destroy_window_checked = NULL;
PFN_xcb_request_check __dbc_xcb_request_check = NULL;
PFN_xcb_send_event __dbc_xcb_send_event = NULL;


static ErrorCode loadBlockcore(void) {
    ErrorCode code = ERR_SUCCESS;
    load(xcb_connect, "xcb_connect")
    load(xcb_connection_has_error, "xcb_connection_has_error")
    load(xcb_disconnect, "xcb_disconnect")
    load(xcb_get_setup, "xcb_get_setup")
    load(xcb_setup_roots_iterator, "xcb_setup_roots_iterator")
    load(xcb_screen_next, "xcb_screen_next")
    load(xcb_generate_id, "xcb_generate_id")
    load(xcb_create_window, "xcb_create_window")
    load(xcb_map_window, "xcb_map_window")
    load(xcb_flush, "xcb_flush")
    load(xcb_unmap_window, "xcb_unmap_window")
    load(xcb_destroy_window, "xcb_destroy_window")
    load(xcb_poll_for_event, "xcb_poll_for_event")
    load(xcb_intern_atom, "xcb_intern_atom")
    load(xcb_intern_atom_reply, "xcb_intern_atom_reply")
    load(xcb_change_property, "xcb_change_property")
    load(xcb_get_geometry, "xcb_get_geometry")
    load(xcb_get_geometry_reply, "xcb_get_geometry_reply")
    load(xcb_destroy_window_checked, "xcb_destroy_window_checked")
    load(xcb_request_check, "xcb_request_check")
    load(xcb_send_event, "xcb_send_event")

fail:
    return code;
}

ErrorCode dbc_libLoadXCB(void) {
    if (isLoaded) { return ERR_SUCCESS; }

    ErrorCode code = ERR_SUCCESS;
    strbuf path = dbc_strbufStack(4096);

    try(dbc_libraryLocate("libxcb.so", &path)) {
        goto end;
    }

    try(dbc_libraryOpen(dbc_strviewFrom(&path), NULL, &libXCB)) {
        goto end;
    }

    try(loadBlockcore()) { goto end; }

end:
    if (code) {
        DBC_TRACE("Loader reports that XCB failed to load: {code}", code);
        dbc_libraryClose(libXCB);
        libXCB = NULL;
        return code;
    }

    isLoaded = true;
    return code;
}

void dbc_libUnloadXCB(void) {
    if (isLoaded) {
        dbc_libraryClose(libXCB);
        isLoaded = false;
        libXCB = NULL;
    }
}

bool dbc_libIsLoadedXCB(void) { return isLoaded; }

bool dbc_libIsAvailableXCB(void) {
    strbuf path = dbc_strbufStack(4096);

    ErrorCode code;
    try(dbc_libraryLocate("libxcb.so", &path)) { return false; }

    return true;
}

#else

ErrorCode dbc_libLoadXCB(void) { return ERR_COMPILED_WITHOUT_SUPPORT; }
void dbc_libUnloadXCB(void) { /* NO OP */ }
bool dbc_libIsLoadedXCB(void) { return false; }
bool dbc_libIsAvailableXCB(void) { return false; }

#endif