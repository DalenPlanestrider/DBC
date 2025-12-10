#ifndef DBC_LIB_WAYLANDEGL_H
#define DBC_LIB_WAYLANDEGL_H

#include "dbc/core/core.h"
#include "dbc/system/file.h"

#if DBC_LIBRARY_WAYLANDEGL_PRESENT
//block 0
#include <dbc/platform/linux/lib/wayland.h>
#include <wayland-egl.h>

#if !DBC_LIBRARY_WAYLANDEGL_STATIC
typedef struct wl_egl_window* (*PFN_wl_egl_window_create)(struct wl_surface* surface, int width, int height);
typedef void (*PFN_wl_egl_window_resize)(struct wl_egl_window* egl_window, int width, int height, int dx, int dy);
typedef void (*PFN_wl_egl_window_destroy)(struct wl_egl_window* egl_window);
typedef void (*PFN_wl_egl_window_get_attached_size)(struct wl_egl_window* egl_window, int* width, int* height);

extern PFN_wl_egl_window_create __dbc_wl_egl_window_create;
extern PFN_wl_egl_window_resize __dbc_wl_egl_window_resize;
extern PFN_wl_egl_window_destroy __dbc_wl_egl_window_destroy;
extern PFN_wl_egl_window_get_attached_size __dbc_wl_egl_window_get_attached_size;

#define wl_egl_window_create(surface, width, height) __dbc_wl_egl_window_create(surface, width, height)
#define wl_egl_window_resize(egl_window, width, height, dx, dy) __dbc_wl_egl_window_resize(egl_window, width, height, dx, dy)
#define wl_egl_window_destroy(egl_window) __dbc_wl_egl_window_destroy(egl_window)
#define wl_egl_window_get_attached_size(egl_window, width, height) __dbc_wl_egl_window_get_attached_size(egl_window, width, height)

#endif //DBC_LIBRARY_WAYLANDEGL_STATIC
//end block 0

#endif //DBC_LIBRARY_WAYLANDEGL_PRESENT

ErrorCode dbc_libLoadWaylandEGL(void);
void dbc_libUnloadWaylandEGL(void);
bool dbc_libIsLoadedWaylandEGL(void);
bool dbc_libIsAvailableWaylandEGL(void);
DBCLibrary* dbc_libGetRawWaylandEGL(void);

#endif //DBC_LIBRARY_WAYLANDEGL_H