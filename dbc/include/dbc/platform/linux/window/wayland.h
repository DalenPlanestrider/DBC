#ifndef DBC_WAYLAND_H
#define DBC_WAYLAND_H

#include "dbc/core/core.h"

#if DBC_LIBRARY_WAYLAND_PRESENT

#include "dbc/window/windowsystem.h"
#include "dbc/window/windowbase.h"
#include "dbc/platform/linux/lib/wayland.h"
#include "dbc/platform/linux/lib/xdg-decoration.h"
#include "dbc/platform/linux/lib/xdg-shell.h"

typedef struct DBDWaylandWindow {
    DBCWindow base;

    // Old wl_surface api
    struct wl_surface* surf;
    struct wl_shell_surface* shell_surf;

    // Newer xdg_surface api
    struct xdg_surface* xdg_surface;
    struct xdg_toplevel* xdg_toplevel;

    struct {
        bool active;
        int fd;
        struct wl_buffer* buffer;
        void* data;
        uint32_t width, height;
    } shm;

    struct zxdg_toplevel_decoration_v1* zxdg_toplevel_decoration;

    DBCFullscreenMode fsMode;
    bool isDecorated;
    double mousex, mousey;
} DBCWaylandWindow;


typedef struct DBCWaylandWindowSystem {
    DBCWindowSystem base;

    struct wl_display* dpy;
    struct wl_registry* registry;
    struct wl_compositor* comp;
    struct wl_shell* shell;
    struct xdg_wm_base* xdg_wm_base;
    struct wl_shm* shm;
    struct zxdg_decoration_manager_v1* decoration_manager;
    struct wl_seat* seat;
    struct wl_egl_widow* egl_window;

    struct wl_pointer* pointer;
    struct wl_keyboard* keyboard;

    size_t maxEvents;
    size_t maxWindows;
    bool* windowUsed;
    DBCWaylandWindow* windows;
    DBCWaylandWindow* currentMouseWindow;
    DBCWaylandWindow* currentKeyboardWindow;
} DBCWaylandWindowSystem;

ErrorCode dbc_wlSupported();
DBCWindowSystem* dbc_wlSystemCreate(DBCAllocator* allocator, DBCWindowSystemContext* ctx);

#endif
#endif // DBC_WAYLAND_H