#ifndef DBC_WAYLAND_H
#define DBC_WAYLAND_H

#include "dbc/core.h"
#include "dbc/file.h"

#include <wayland-util.h>

CPPGUARD

#define WL_MARSHAL_FLAG_DESTROY (1 << 0)
struct wl_event_queue;
struct wl_egl_window;
struct wl_surface;

typedef void (*wl_log_func_t)(const char*, va_list);
typedef int (*wl_dispatcher_func_t)(const void*, void*, uint32_t, const struct wl_message*, union wl_argument*);

typedef struct WLLibContext {
    DBCLibrary lib;
    const struct wl_interface* display_interface;
    const struct wl_interface* registry_interface;
    const struct wl_interface* callback_interface;
    const struct wl_interface* compositor_interface;
    const struct wl_interface* shm_pool_interface;
    const struct wl_interface* shm_interface;
    const struct wl_interface* buffer_interface;
    const struct wl_interface* data_offer_interface;
    const struct wl_interface* data_source_interface;
    const struct wl_interface* data_device_interface;
    const struct wl_interface* data_device_manager_interface;
    const struct wl_interface* shell_interface;
    const struct wl_interface* shell_surface_interface;
    const struct wl_interface* surface_interface;
    const struct wl_interface* seat_interface;
    const struct wl_interface* pointer_interface;
    const struct wl_interface* keyboard_interface;
    const struct wl_interface* touch_interface;
    const struct wl_interface* output_interface;
    const struct wl_interface* region_interface;
    const struct wl_interface* subcompositor_interface;
    const struct wl_interface* subsurface_interface;
    void (*event_queue_destroy)(struct wl_event_queue*);
    struct wl_proxy* (*proxy_marshal_flags)(struct wl_proxy*, uint32_t, const struct wl_interface*, uint32_t, uint32_t, ...);
    struct wl_proxy* (*proxy_marshal_array_flags)(struct wl_proxy*, uint32_t, const struct wl_interface*, uint32_t, uint32_t, union wl_argument*);
    void (*proxy_marshal)(struct wl_proxy*, uint32_t, ...);
    void (*proxy_marshal_array)(struct wl_proxy*, uint32_t, ...);
    struct wl_proxy* (*proxy_create)(struct wl_proxy*, const struct wl_interface*);
    void* (*proxy_create_wrapper)(void*);
    void (*proxy_wrapper_destroy)(void*);
    struct wl_proxy* (*proxy_marshal_constructor)(struct wl_proxy*, uint32_t, const struct wl_interface*, ...);
    struct wl_proxy* (*proxy_marshal_constructor_versioned)(struct wl_proxy*, uint32_t, const struct wl_interface*, uint32_t, ...);
    struct wl_proxy* (*proxy_marshal_array_constructor)(struct wl_proxy*,uint32_t,union wl_argument*,const struct wl_interface*);
    struct wl_proxy* (*proxy_marshal_array_constructor_versioned)(struct wl_proxy*, uint32_t, union wl_argument*, const struct wl_interface*, uint32_t);
    void (*proxy_destroy)(struct wl_proxy*);
    int (*proxy_add_listener)(struct wl_proxy*, void (**implementation)(void), void*);
    const void* (*proxy_get_listener)(struct wl_proxy*);
    int (*proxy_add_dispatcher)(struct wl_proxy*, wl_dispatcher_func_t, const void*, void*);
    void (*proxy_set_user_data)(struct wl_proxy*, void*);
    void* (*proxy_get_user_data)(struct wl_proxy*);
    uint32_t (*proxy_get_version)(struct wl_proxy*);
    uint32_t (*proxy_get_id)(struct wl_proxy*);
    void (*proxy_set_tag)(struct wl_proxy*, const char* const*);
    const char* const* (*proxy_get_tag)(struct wl_proxy*);
    const char* (*proxy_get_class)(struct wl_proxy*);
    void (*proxy_set_queue)(struct wl_proxy*, struct wl_event_queue*);
    struct wl_display* (*display_connect)(const char*);
    struct wl_display* (*display_connect_to_fd)(int);
    void (*display_disconnect)(struct wl_display*);
    int (*display_get_fd)(struct wl_display*);
    int (*display_dispatch)(struct wl_display*);
    int (*display_dispatch_queue)(struct wl_display*, struct wl_event_queue*);
    int (*display_dispatch_queue_pending)(struct wl_display*, struct wl_event_queue*);
    int (*display_dispatch_pending)(struct wl_display*);
    int (*display_get_error)(struct wl_display*);
    uint32_t (*display_get_protocol_error)(struct wl_display*, const struct wl_interface**, uint32_t*);
    int (*display_flush)(struct wl_display*);
    int (*display_roundtrip_queue)(struct wl_display*, struct wl_event_queue*);
    int (*display_roundtrip)(struct wl_display*);
    struct wl_event_queue* (*display_create_queue)(struct wl_display*);
    int (*display_prepare_read_queue)(struct wl_display*, struct wl_event_queue*);
    int (*display_prepare_read)(struct wl_display*);
    void (*display_cancel_read)(struct wl_display*);
    int (*display_read_events)(struct wl_display*);
    void (*log_set_handler_client)(wl_log_func_t);
} WLLibContext;

typedef struct WLEGLLibContext {
    DBCLibrary lib;

    struct wl_egl_window* (*egl_window_create)(struct wl_surface *surface, int width, int height);
    void (*egl_window_destroy)(struct wl_egl_window *egl_window);
    void (*egl_window_resize)(struct wl_egl_window *egl_window, int width, int height, int dx, int dy);
    void (*egl_window_get_attached_size)(struct wl_egl_window *egl_window, int *width, int *height);
} WLEGLLibContext;

extern WLLibContext wl;
extern WLEGLLibContext wlegl;


#define wl_display_interface (*wl.display_interface)
#define wl_registry_interface (*wl.registry_interface)
#define wl_callback_interface (*wl.callback_interface)
#define wl_compositor_interface (*wl.compositor_interface)
#define wl_shm_pool_interface (*wl.shm_pool_interface)
#define wl_shm_interface (*wl.shm_interface)
#define wl_buffer_interface (*wl.buffer_interface)
#define wl_data_offer_interface (*wl.data_offer_interface)
#define wl_data_source_interface (*wl.data_source_interface)
#define wl_data_device_interface (*wl.data_device_interface)
#define wl_data_device_manager_interface (*wl.data_device_manager_interface)
#define wl_shell_interface (*wl.shell_interface)
#define wl_shell_surface_interface (*wl.shell_surface_interface)
#define wl_surface_interface (*wl.surface_interface)
#define wl_seat_interface (*wl.seat_interface)
#define wl_pointer_interface (*wl.pointer_interface)
#define wl_keyboard_interface (*wl.keyboard_interface)
#define wl_touch_interface (*wl.touch_interface)
#define wl_output_interface (*wl.output_interface)
#define wl_region_interface (*wl.region_interface)
#define wl_subcompositor_interface (*wl.subcompositor_interface)
#define wl_subsurface_interface (*wl.subsurface_interface)

#define wl_event_queue_destroy(q) wl.event_queue_destroy(q)
#define wl_proxy_marshal_flags(p, o, i, v, f, ...) wl.proxy_marshal_flags(p, o, i, v, f, ##__VA_ARGS__)
#define wl_proxy_marshal_array_flags(p, o, i, v, f, a) wl.proxy_marshal_array_flags(p, o, i, v, f, a)
#define wl_proxy_marshal(p, o, ...) wl.proxy_marshal(p, o, ##__VA_ARGS__)
#define wl_proxy_marshal_array(p, o, a) wl.proxy_marshal_array(p, o, a)
#define wl_proxy_create(f, i) wl.proxy_create(f, i)
#define wl_proxy_create_wrapper(p) wl.proxy_create_wrapper(p)
#define wl_proxy_wrapper_destroy(pw) wl.proxy_wrapper_destroy(pw)
#define wl_proxy_marshal_constructor(p, o, i, ...) wl.proxy_marshal_constructor(p, o, i, ##__VA_ARGS__)
#define wl_proxy_marshal_constructor_versioned(p, o, i, v, ...) wl.proxy_marshal_constructor(p, o, i, v, ##__VA_ARGS__)
#define wl_proxy_marshal_array_constructor(p, o, a, i) wl.proxy_marshal_array_constructor(p, o, a, i)
#define wl_proxy_marshal_array_constructor_versioned(p, o, a, i, v) wl.proxy_marshal_array_constructor_versioned(p, o, a, i, v)
#define wl_proxy_destroy(p) wl.proxy_destroy(p)
#define wl_proxy_add_listener(p, i, d) wl.proxy_add_listener(p, i, d)
#define wl_proxy_get_listener(p) wl.proxy_get_listener(p)
#define wl_proxy_add_dispatcher(p, df, dd, d) wl.proxy_add_dispatcher(p, df, dd, d)
#define wl_proxy_set_user_data(p, ud) wl.proxy_set_user_data(p, ud)
#define wl_proxy_get_user_data(p) wl.proxy_get_user_data(p)
#define wl_proxy_get_version(p) wl.proxy_get_version(p)
#define wl_proxy_get_id(p) wl.proxy_get_id(p)
#define wl_proxy_set_tag(p, t) wl.proxy_set_tag(p, t)
#define wl_proxy_get_tag(p) wl.proxy_get_tag(p)
#define wl_proxy_get_class(p) wl.proxy_get_class(p)
#define wl_proxy_set_queue(p, q) wl.proxy_set_queue(p, q)
#define wl_display_connect(n) wl.display_connect(n)
#define wl_display_connect_to_fd(fd) wl.display_connect_to_fd(fd)
#define wl_display_disconnect(d) wl.display_disconnect(d)
#define wl_display_get_fd(d) wl.display_get_fd(d)
#define wl_display_dispatch(d) wl.display_dispatch(d)
#define wl_display_dispatch_queue(d, q) wl.display_dispatch_queue(d, q)
#define wl_display_dispatch_queue_pending(d, q) wl.display_dispatch_queue_pending(d, q)
#define wl_display_dispatch_pending(d) wl.display_dispatch_pending(d)
#define wl_display_get_error(d) wl.display_get_error(d)
#define wl_display_get_protocol_error(d, if, id) wl.display_get_protocol_error(d, if, id)
#define wl_display_flush(d) wl.display_flush(d)
#define wl_display_roundtrip_queue(d, q) wl.display_roundtrip_queue(d, q)
#define wl_display_roundtrip(d) wl.display_roundtrip(d)
#define wl_display_create_queue(d) wl.display_create_queue(d)
#define wl_display_prepare_read_queue(d, q) wl.display_prepare_read_queue(d, q)
#define wl_display_prepare_read(d) wl.display_prepare_read(d)
#define wl_display_cancel_read(d) wl.display_cancel_read(d)
#define wl_display_read_events(d) wl.display_read_events(d)
#define wl_log_set_handler_client(h) wl.log_set_handler_client(h)

#define wl_egl_window_create(surf, w, h) wl.egl_window_create(surf, w, h)
#define wl_egl_window_destroy(win) wl.egl_window_destroy(win)
#define wl_egl_window_resize(win, w, h, x, y) wl.egl_window_resize(win, w, h, x, y)
#define wl_egl_window_get_attached_size(win, w, h) wl.egl_window_get_attached_size(win, w, h)

#define WAYLAND_CLIENT_CORE_H // Disable standard implementation.
#define WL_DISPLAY_INTERFACE
#define WL_REGISTRY_INTERFACE
#define WL_CALLBACK_INTERFACE
#define WL_COMPOSITOR_INTERFACE
#define WL_SHM_POOL_INTERFACE
#define WL_SHM_INTERFACE
#define WL_BUFFER_INTERFACE
#define WL_DATA_OFFER_INTERFACE
#define WL_DATA_SOURCE_INTERFACE
#define WL_DATA_DEVICE_INTERFACE
#define WL_DATA_DEVICE_MANAGER_INTERFACE
#define WL_SHELL_INTERFACE
#define WL_SHELL_SURFACE_INTERFACE
#define WL_SURFACE_INTERFACE
#define WL_SEAT_INTERFACE
#define WL_POINTER_INTERFACE
#define WL_KEYBOARD_INTERFACE
#define WL_TOUCH_INTERFACE
#define WL_OUTPUT_INTERFACE
#define WL_REGION_INTERFACE
#define WL_SUBCOMPOSITOR_INTERFACE
#define WL_SUBSURFACE_INTERFACE

CPPEND

#include <wayland-client-protocol.h>
#include "xdg-shell.h"
#include "xdg-decoration.h"






#include "dbc/window.h"


typedef struct WLEnvironment {
    struct wl_display* dpy;
    struct wl_registry* registry;
    struct wl_compositor* comp;
    struct wl_shell* shell;
    struct xdg_wm_base* xdg_wm_base;
    struct zxdg_decoration_manager_v1* decoration_manager;
} WLEnvironment;

extern WLEnvironment wlenv;

typedef struct WLWindow {
    DBCOptWindow base;

    // Old wl_surface api
    struct wl_surface* surf;
    struct wl_shell_surface* shell_surf;

    // Newer xdg_surface api
    struct xdg_surface* xdg_surface;
    struct xdg_toplevel* xdg_toplevel;

    struct zxdg_toplevel_decoration_v1* zxdg_toplevel_decoration;

    DBCFullscreenMode fsMode;
    bool isDecorated;
} WLWindow;




#endif //DBC_WAYLAND_H