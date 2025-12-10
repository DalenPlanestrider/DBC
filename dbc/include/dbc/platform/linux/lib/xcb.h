#ifndef DBC_LIB_XCB_H
#define DBC_LIB_XCB_H

#include "dbc/core/core.h"
#include "dbc/system/file.h"

#if DBC_LIBRARY_XCB_PRESENT
//block core
#include <xcb/xcb.h>

#if !DBC_LIBRARY_XCB_STATIC
typedef xcb_connection_t* (*PFN_xcb_connect)(const char* display, int* screen);
typedef bool (*PFN_xcb_connection_has_error)(xcb_connection_t* conn);
typedef void (*PFN_xcb_disconnect)(xcb_connection_t* conn);
typedef xcb_setup_t* (*PFN_xcb_get_setup)(xcb_connection_t* conn);
typedef xcb_screen_iterator_t (*PFN_xcb_setup_roots_iterator)(xcb_setup_t* r);
typedef void (*PFN_xcb_screen_next)(xcb_screen_iterator_t* iter);
typedef uint32_t (*PFN_xcb_generate_id)(xcb_connection_t* conn);
typedef xcb_void_cookie_t (*PFN_xcb_create_window)(xcb_connection_t* conn, uint8_t depth, xcb_window_t windowID, xcb_window_t parent, int16_t x, int16_t y, uint16_t width, uint16_t height, uint16_t borderWidth, uint16_t windowClass, xcb_visualid_t visual, uint32_t valueMask, const void* valueList);
typedef xcb_void_cookie_t (*PFN_xcb_map_window)(xcb_connection_t* conn, xcb_window_t winid);
typedef int (*PFN_xcb_flush)(xcb_connection_t* conn);
typedef xcb_void_cookie_t (*PFN_xcb_unmap_window)(xcb_connection_t* conn, xcb_window_t winid);
typedef xcb_void_cookie_t (*PFN_xcb_destroy_window)(xcb_connection_t* conn, xcb_window_t winid);
typedef xcb_generic_event_t* (*PFN_xcb_poll_for_event)(xcb_connection_t* conn);
typedef xcb_intern_atom_cookie_t (*PFN_xcb_intern_atom)(xcb_connection_t* conn, uint8_t onlyIfExists, uint16_t namelen, const char* name);
typedef xcb_intern_atom_reply_t* (*PFN_xcb_intern_atom_reply)(xcb_connection_t* conn, xcb_intern_atom_cookie_t cookie, xcb_generic_error_t* errOut);
typedef xcb_void_cookie_t (*PFN_xcb_change_property)(xcb_connection_t* conn, uint8_t mode, xcb_window_t winid, xcb_atom_t property, xcb_atom_t type, uint8_t format, uint32_t dataLen, const void* data);
typedef xcb_get_geometry_cookie_t (*PFN_xcb_get_geometry)(xcb_connection_t* conn, xcb_drawable_t drawable);
typedef xcb_get_geometry_reply_t* (*PFN_xcb_get_geometry_reply)(xcb_connection_t* conn, xcb_get_geometry_cookie_t cookie, xcb_generic_error_t** e);
typedef xcb_void_cookie_t (*PFN_xcb_destroy_window_checked)(xcb_connection_t* conn, xcb_window_t window);
typedef xcb_generic_error_t* (*PFN_xcb_request_check)(xcb_connection_t* conn, xcb_void_cookie_t cookie);
typedef xcb_void_cookie_t (*PFN_xcb_send_event)(xcb_connection_t* conn, uint8_t propagate, xcb_window_t destination, uint32_t event_mask, const char* event);

extern PFN_xcb_connect __dbc_xcb_connect;
extern PFN_xcb_connection_has_error __dbc_xcb_connection_has_error;
extern PFN_xcb_disconnect __dbc_xcb_disconnect;
extern PFN_xcb_get_setup __dbc_xcb_get_setup;
extern PFN_xcb_setup_roots_iterator __dbc_xcb_setup_roots_iterator;
extern PFN_xcb_screen_next __dbc_xcb_screen_next;
extern PFN_xcb_generate_id __dbc_xcb_generate_id;
extern PFN_xcb_create_window __dbc_xcb_create_window;
extern PFN_xcb_map_window __dbc_xcb_map_window;
extern PFN_xcb_flush __dbc_xcb_flush;
extern PFN_xcb_unmap_window __dbc_xcb_unmap_window;
extern PFN_xcb_destroy_window __dbc_xcb_destroy_window;
extern PFN_xcb_poll_for_event __dbc_xcb_poll_for_event;
extern PFN_xcb_intern_atom __dbc_xcb_intern_atom;
extern PFN_xcb_intern_atom_reply __dbc_xcb_intern_atom_reply;
extern PFN_xcb_change_property __dbc_xcb_change_property;
extern PFN_xcb_get_geometry __dbc_xcb_get_geometry;
extern PFN_xcb_get_geometry_reply __dbc_xcb_get_geometry_reply;
extern PFN_xcb_destroy_window_checked __dbc_xcb_destroy_window_checked;
extern PFN_xcb_request_check __dbc_xcb_request_check;
extern PFN_xcb_send_event __dbc_xcb_send_event;

#define xcb_connect(display, screen) __dbc_xcb_connect(display, screen)
#define xcb_connection_has_error(conn) __dbc_xcb_connection_has_error(conn)
#define xcb_disconnect(conn) __dbc_xcb_disconnect(conn)
#define xcb_get_setup(conn) __dbc_xcb_get_setup(conn)
#define xcb_setup_roots_iterator(r) __dbc_xcb_setup_roots_iterator(r)
#define xcb_screen_next(iter) __dbc_xcb_screen_next(iter)
#define xcb_generate_id(conn) __dbc_xcb_generate_id(conn)
#define xcb_create_window(conn, depth, windowID, parent, x, y, width, height, borderWidth, windowClass, visual, valueMask, valueList) __dbc_xcb_create_window(conn, depth, windowID, parent, x, y, width, height, borderWidth, windowClass, visual, valueMask, valueList)
#define xcb_map_window(conn, winid) __dbc_xcb_map_window(conn, winid)
#define xcb_flush(conn) __dbc_xcb_flush(conn)
#define xcb_unmap_window(conn, winid) __dbc_xcb_unmap_window(conn, winid)
#define xcb_destroy_window(conn, winid) __dbc_xcb_destroy_window(conn, winid)
#define xcb_poll_for_event(conn) __dbc_xcb_poll_for_event(conn)
#define xcb_intern_atom(conn, onlyIfExists, namelen, name) __dbc_xcb_intern_atom(conn, onlyIfExists, namelen, name)
#define xcb_intern_atom_reply(conn, cookie, errOut) __dbc_xcb_intern_atom_reply(conn, cookie, errOut)
#define xcb_change_property(conn, mode, winid, property, type, format, dataLen, data) __dbc_xcb_change_property(conn, mode, winid, property, type, format, dataLen, data)
#define xcb_get_geometry(conn, drawable) __dbc_xcb_get_geometry(conn, drawable)
#define xcb_get_geometry_reply(conn, cookie, e) __dbc_xcb_get_geometry_reply(conn, cookie, e)
#define xcb_destroy_window_checked(conn, window) __dbc_xcb_destroy_window_checked(conn, window)
#define xcb_request_check(conn, cookie) __dbc_xcb_request_check(conn, cookie)
#define xcb_send_event(conn, propagate, destination, event_mask, event) __dbc_xcb_send_event(conn, propagate, destination, event_mask, event)

#endif //DBC_LIBRARY_XCB_STATIC
//end block core

#endif //DBC_LIBRARY_XCB_PRESENT

ErrorCode dbc_libLoadXCB(void);
void dbc_libUnloadXCB(void);
bool dbc_libIsLoadedXCB(void);
bool dbc_libIsAvailableXCB(void);
DBCLibrary* dbc_libGetRawXCB(void);

#endif //DBC_LIBRARY_XCB_H