#ifndef DBC_LIB_XCB_EWMH_H
#define DBC_LIB_XCB_EWMH_H

#include "dbc/core/core.h"
#include "dbc/system/file.h"

#if DBC_LIBRARY_XCB_EWMH_PRESENT
//block 0
#include <xcb/xcb_ewmh.h>

#if !DBC_LIBRARY_XCB_EWMH_STATIC
typedef xcb_intern_atom_cookie_t* (*PFN_xcb_ewmh_init_atoms)(xcb_connection_t* conn, xcb_ewmh_connection_t* ewmh);
typedef uint8_t (*PFN_xcb_ewmh_init_atoms_replies)(xcb_ewmh_connection_t* ewmh, xcb_intern_atom_cookie_t* ewmh_cookies, xcb_generic_error_t** errors);
typedef xcb_void_cookie_t (*PFN_xcb_ewmh_set_wm_name)(xcb_ewmh_connection_t* ewmh, xcb_window_t window, uint32_t strings_len, const char* strings);

extern PFN_xcb_ewmh_init_atoms __dbc_xcb_ewmh_init_atoms;
extern PFN_xcb_ewmh_init_atoms_replies __dbc_xcb_ewmh_init_atoms_replies;
extern PFN_xcb_ewmh_set_wm_name __dbc_xcb_ewmh_set_wm_name;

#define xcb_ewmh_init_atoms(conn, ewmh) __dbc_xcb_ewmh_init_atoms(conn, ewmh)
#define xcb_ewmh_init_atoms_replies(ewmh, ewmh_cookies, errors) __dbc_xcb_ewmh_init_atoms_replies(ewmh, ewmh_cookies, errors)
#define xcb_ewmh_set_wm_name(ewmh, window, strings_len, strings) __dbc_xcb_ewmh_set_wm_name(ewmh, window, strings_len, strings)

#endif //DBC_LIBRARY_XCB_EWMH_STATIC
//end block 0

#endif //DBC_LIBRARY_XCB_EWMH_PRESENT

ErrorCode dbc_libLoadXCB_EWMH(void);
void dbc_libUnloadXCB_EWMH(void);
bool dbc_libIsLoadedXCB_EWMH(void);
bool dbc_libIsAvailableXCB_EWMH(void);
DBCLibrary* dbc_libGetRawXCB_EWMH(void);

#endif //DBC_LIBRARY_XCB_EWMH_H