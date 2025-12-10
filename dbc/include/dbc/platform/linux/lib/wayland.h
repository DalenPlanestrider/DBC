#ifndef DBC_LIB_WAYLAND_H
#define DBC_LIB_WAYLAND_H

#include "dbc/core/core.h"
#include "dbc/system/file.h"

#if DBC_LIBRARY_WAYLAND_PRESENT
//block setup
#include <wayland-util.h>

#define WL_MARSHAL_FLAG_DESTROY (1 << 0)
struct wl_event_queue;
struct wl_egl_window;
struct wl_surface;
typedef void (*wl_log_func_t)(const char*, va_list);
typedef int (*wl_dispatcher_func_t)(const void*, void*, uint32_t, const struct wl_message*, union wl_argument*);
typedef void (*wl_listener_func_t)(void); // To handle wl_proxy_add_listener formatting

#if !DBC_LIBRARY_WAYLAND_STATIC
typedef void (*PFN_wl_event_queue_destroy)(struct wl_event_queue* queue);
typedef struct wl_proxy* (*PFN_wl_proxy_marshal_flags)(struct wl_proxy* proxy, uint32_t opcode, const struct wl_interface* interface, uint32_t version, uint32_t flags, ...);
typedef struct wl_proxy* (*PFN_wl_proxy_marshal_array_flags)(struct wl_proxy* proxy, uint32_t opcode, const struct wl_interface* interface, uint32_t version, uint32_t flags, union wl_argument* args);
typedef void (*PFN_wl_proxy_marshal)(struct wl_proxy* proxy, uint32_t opcode, union wl_argument* argument, ...);
typedef void (*PFN_wl_proxy_marshal_array)(struct wl_proxy* p, uint32_t opcode, union wl_argument* args);
typedef struct wl_proxy* (*PFN_wl_proxy_create)(struct wl_proxy* factory, const struct wl_interface* interface);
typedef void* (*PFN_wl_proxy_create_wrapper)(void* proxy);
typedef void (*PFN_wl_proxy_wrapper_destroy)(void* proxy_wrapper);
typedef struct wl_proxy* (*PFN_wl_proxy_marshal_constructor)(struct wl_proxy* proxy, uint32_t opcode, const struct wl_interface* interface, ...);
typedef struct wl_proxy* (*PFN_wl_proxy_marshal_constructor_versioned)(struct wl_proxy* proxy, uint32_t opcode, const struct wl_interface* interface, uint32_t version, ...);
typedef struct wl_proxy* (*PFN_wl_proxy_marshal_array_constructor)(struct wl_proxy* proxy, uint32_t opcode, union wl_argument* args, const struct wl_interface* interface);
typedef struct wl_proxy* (*PFN_wl_proxy_marshal_array_constructor_versioned)(struct wl_proxy* proxy, uint32_t opcode, union wl_argument* args, const struct wl_interface* interface, uint32_t version);
typedef void (*PFN_wl_proxy_destroy)(struct wl_proxy* proxy);
typedef int (*PFN_wl_proxy_add_listener)(struct wl_proxy* proxy, wl_listener_func_t* implementation, void* data);
typedef const void* (*PFN_wl_proxy_get_listener)(struct wl_proxy* proxy);
typedef int (*PFN_wl_proxy_add_dispatcher)(struct wl_proxy* proxy, wl_dispatcher_func_t dispatcher_func, const void* dispatcher_data, void* data);
typedef void (*PFN_wl_proxy_set_user_data)(struct wl_proxy* proxy, void* user_data);
typedef void* (*PFN_wl_proxy_get_user_data)(struct wl_proxy* proxy);
typedef uint32_t (*PFN_wl_proxy_get_version)(struct wl_proxy* proxy);
typedef uint32_t (*PFN_wl_proxy_get_id)(struct wl_proxy* proxy);
typedef void (*PFN_wl_proxy_set_tag)(struct wl_proxy* proxy, const char * const * tag);
typedef const char * const * (*PFN_wl_proxy_get_tag)(struct wl_proxy* proxy);
typedef const char* (*PFN_wl_proxy_get_class)(struct wl_proxy* proxy);
typedef struct wl_display* (*PFN_wl_proxy_get_display)(struct wl_proxy* proxy);
typedef void (*PFN_wl_proxy_set_queue)(struct wl_proxy* proxy, struct wl_event_queue* queue);
typedef struct wl_event_queue* (*PFN_wl_proxy_get_queue)(const struct wl_proxy* proxy);
typedef const char* (*PFN_wl_event_queue_get_name)(const struct wl_event_queue* queue);
typedef struct wl_display* (*PFN_wl_display_connect)(const char* name);
typedef struct wl_display* (*PFN_wl_display_connect_to_fd)(int fd);
typedef void (*PFN_wl_display_disconnect)(struct wl_display* display);
typedef int (*PFN_wl_display_get_fd)(struct wl_display* display);
typedef int (*PFN_wl_display_dispatch)(struct wl_display* display);
typedef int (*PFN_wl_display_dispatch_queue)(struct wl_display* display, struct wl_event_queue* queue);
typedef int (*PFN_wl_display_dispatch_queue_pending)(struct wl_display* display, struct wl_event_queue* queue);
typedef int (*PFN_wl_display_dispatch_pending)(struct wl_display* display);
typedef int (*PFN_wl_display_get_error)(struct wl_display* display);
typedef uint32_t (*PFN_wl_display_get_protocol_error)(struct wl_display* display, const struct wl_interface** interface, uint32_t* id);
typedef int (*PFN_wl_display_flush)(struct wl_display* display);
typedef int (*PFN_wl_display_roundtrip_queue)(struct wl_display* display, struct wl_event_queue* queue);
typedef int (*PFN_wl_display_roundtrip)(struct wl_display* display);
typedef struct wl_event_queue* (*PFN_wl_display_create_queue)(struct wl_display* display);
typedef struct wl_event_queue* (*PFN_wl_display_create_queue_with_name)(struct wl_display* display, const char* name);
typedef int (*PFN_wl_display_prepare_read_queue)(struct wl_display* display, struct wl_event_queue* queue);
typedef int (*PFN_wl_display_prepare_read)(struct wl_display* display);
typedef void (*PFN_wl_display_cancel_read)(struct wl_display* display);
typedef int (*PFN_wl_display_read_events)(struct wl_display* display);
typedef void (*PFN_wl_log_set_handler_client)(wl_log_func_t handler);
typedef void (*PFN_wl_display_set_max_buffer_size)(struct wl_display* display, size_t max_buffer_size);

extern PFN_wl_event_queue_destroy __dbc_wl_event_queue_destroy;
extern PFN_wl_proxy_marshal_flags __dbc_wl_proxy_marshal_flags;
extern PFN_wl_proxy_marshal_array_flags __dbc_wl_proxy_marshal_array_flags;
extern PFN_wl_proxy_marshal __dbc_wl_proxy_marshal;
extern PFN_wl_proxy_marshal_array __dbc_wl_proxy_marshal_array;
extern PFN_wl_proxy_create __dbc_wl_proxy_create;
extern PFN_wl_proxy_create_wrapper __dbc_wl_proxy_create_wrapper;
extern PFN_wl_proxy_wrapper_destroy __dbc_wl_proxy_wrapper_destroy;
extern PFN_wl_proxy_marshal_constructor __dbc_wl_proxy_marshal_constructor;
extern PFN_wl_proxy_marshal_constructor_versioned __dbc_wl_proxy_marshal_constructor_versioned;
extern PFN_wl_proxy_marshal_array_constructor __dbc_wl_proxy_marshal_array_constructor;
extern PFN_wl_proxy_marshal_array_constructor_versioned __dbc_wl_proxy_marshal_array_constructor_versioned;
extern PFN_wl_proxy_destroy __dbc_wl_proxy_destroy;
extern PFN_wl_proxy_add_listener __dbc_wl_proxy_add_listener;
extern PFN_wl_proxy_get_listener __dbc_wl_proxy_get_listener;
extern PFN_wl_proxy_add_dispatcher __dbc_wl_proxy_add_dispatcher;
extern PFN_wl_proxy_set_user_data __dbc_wl_proxy_set_user_data;
extern PFN_wl_proxy_get_user_data __dbc_wl_proxy_get_user_data;
extern PFN_wl_proxy_get_version __dbc_wl_proxy_get_version;
extern PFN_wl_proxy_get_id __dbc_wl_proxy_get_id;
extern PFN_wl_proxy_set_tag __dbc_wl_proxy_set_tag;
extern PFN_wl_proxy_get_tag __dbc_wl_proxy_get_tag;
extern PFN_wl_proxy_get_class __dbc_wl_proxy_get_class;
extern PFN_wl_proxy_get_display __dbc_wl_proxy_get_display;
extern PFN_wl_proxy_set_queue __dbc_wl_proxy_set_queue;
extern PFN_wl_proxy_get_queue __dbc_wl_proxy_get_queue;
extern PFN_wl_event_queue_get_name __dbc_wl_event_queue_get_name;
extern PFN_wl_display_connect __dbc_wl_display_connect;
extern PFN_wl_display_connect_to_fd __dbc_wl_display_connect_to_fd;
extern PFN_wl_display_disconnect __dbc_wl_display_disconnect;
extern PFN_wl_display_get_fd __dbc_wl_display_get_fd;
extern PFN_wl_display_dispatch __dbc_wl_display_dispatch;
extern PFN_wl_display_dispatch_queue __dbc_wl_display_dispatch_queue;
extern PFN_wl_display_dispatch_queue_pending __dbc_wl_display_dispatch_queue_pending;
extern PFN_wl_display_dispatch_pending __dbc_wl_display_dispatch_pending;
extern PFN_wl_display_get_error __dbc_wl_display_get_error;
extern PFN_wl_display_get_protocol_error __dbc_wl_display_get_protocol_error;
extern PFN_wl_display_flush __dbc_wl_display_flush;
extern PFN_wl_display_roundtrip_queue __dbc_wl_display_roundtrip_queue;
extern PFN_wl_display_roundtrip __dbc_wl_display_roundtrip;
extern PFN_wl_display_create_queue __dbc_wl_display_create_queue;
extern PFN_wl_display_create_queue_with_name __dbc_wl_display_create_queue_with_name;
extern PFN_wl_display_prepare_read_queue __dbc_wl_display_prepare_read_queue;
extern PFN_wl_display_prepare_read __dbc_wl_display_prepare_read;
extern PFN_wl_display_cancel_read __dbc_wl_display_cancel_read;
extern PFN_wl_display_read_events __dbc_wl_display_read_events;
extern PFN_wl_log_set_handler_client __dbc_wl_log_set_handler_client;
extern PFN_wl_display_set_max_buffer_size __dbc_wl_display_set_max_buffer_size;

#define wl_event_queue_destroy(queue) __dbc_wl_event_queue_destroy(queue)
#define wl_proxy_marshal_flags(proxy, opcode, interface, version, flags, ...) __dbc_wl_proxy_marshal_flags(proxy, opcode, interface, version, flags, ##__VA_ARGS__)
#define wl_proxy_marshal_array_flags(proxy, opcode, interface, version, flags, args) __dbc_wl_proxy_marshal_array_flags(proxy, opcode, interface, version, flags, args)
#define wl_proxy_marshal(proxy, opcode, argument, ...) __dbc_wl_proxy_marshal(proxy, opcode, argument, ##__VA_ARGS__)
#define wl_proxy_marshal_array(p, opcode, args) __dbc_wl_proxy_marshal_array(p, opcode, args)
#define wl_proxy_create(factory, interface) __dbc_wl_proxy_create(factory, interface)
#define wl_proxy_create_wrapper(proxy) __dbc_wl_proxy_create_wrapper(proxy)
#define wl_proxy_wrapper_destroy(proxy_wrapper) __dbc_wl_proxy_wrapper_destroy(proxy_wrapper)
#define wl_proxy_marshal_constructor(proxy, opcode, interface, ...) __dbc_wl_proxy_marshal_constructor(proxy, opcode, interface, ##__VA_ARGS__)
#define wl_proxy_marshal_constructor_versioned(proxy, opcode, interface, version, ...) __dbc_wl_proxy_marshal_constructor_versioned(proxy, opcode, interface, version, ##__VA_ARGS__)
#define wl_proxy_marshal_array_constructor(proxy, opcode, args, interface) __dbc_wl_proxy_marshal_array_constructor(proxy, opcode, args, interface)
#define wl_proxy_marshal_array_constructor_versioned(proxy, opcode, args, interface, version) __dbc_wl_proxy_marshal_array_constructor_versioned(proxy, opcode, args, interface, version)
#define wl_proxy_destroy(proxy) __dbc_wl_proxy_destroy(proxy)
#define wl_proxy_add_listener(proxy, implementation, data) __dbc_wl_proxy_add_listener(proxy, implementation, data)
#define wl_proxy_get_listener(proxy) __dbc_wl_proxy_get_listener(proxy)
#define wl_proxy_add_dispatcher(proxy, dispatcher_func, dispatcher_data, data) __dbc_wl_proxy_add_dispatcher(proxy, dispatcher_func, dispatcher_data, data)
#define wl_proxy_set_user_data(proxy, user_data) __dbc_wl_proxy_set_user_data(proxy, user_data)
#define wl_proxy_get_user_data(proxy) __dbc_wl_proxy_get_user_data(proxy)
#define wl_proxy_get_version(proxy) __dbc_wl_proxy_get_version(proxy)
#define wl_proxy_get_id(proxy) __dbc_wl_proxy_get_id(proxy)
#define wl_proxy_set_tag(proxy, tag) __dbc_wl_proxy_set_tag(proxy, tag)
#define wl_proxy_get_tag(proxy) __dbc_wl_proxy_get_tag(proxy)
#define wl_proxy_get_class(proxy) __dbc_wl_proxy_get_class(proxy)
#define wl_proxy_get_display(proxy) __dbc_wl_proxy_get_display(proxy)
#define wl_proxy_set_queue(proxy, queue) __dbc_wl_proxy_set_queue(proxy, queue)
#define wl_proxy_get_queue(proxy) __dbc_wl_proxy_get_queue(proxy)
#define wl_event_queue_get_name(queue) __dbc_wl_event_queue_get_name(queue)
#define wl_display_connect(name) __dbc_wl_display_connect(name)
#define wl_display_connect_to_fd(fd) __dbc_wl_display_connect_to_fd(fd)
#define wl_display_disconnect(display) __dbc_wl_display_disconnect(display)
#define wl_display_get_fd(display) __dbc_wl_display_get_fd(display)
#define wl_display_dispatch(display) __dbc_wl_display_dispatch(display)
#define wl_display_dispatch_queue(display, queue) __dbc_wl_display_dispatch_queue(display, queue)
#define wl_display_dispatch_queue_pending(display, queue) __dbc_wl_display_dispatch_queue_pending(display, queue)
#define wl_display_dispatch_pending(display) __dbc_wl_display_dispatch_pending(display)
#define wl_display_get_error(display) __dbc_wl_display_get_error(display)
#define wl_display_get_protocol_error(display, interface, id) __dbc_wl_display_get_protocol_error(display, interface, id)
#define wl_display_flush(display) __dbc_wl_display_flush(display)
#define wl_display_roundtrip_queue(display, queue) __dbc_wl_display_roundtrip_queue(display, queue)
#define wl_display_roundtrip(display) __dbc_wl_display_roundtrip(display)
#define wl_display_create_queue(display) __dbc_wl_display_create_queue(display)
#define wl_display_create_queue_with_name(display, name) __dbc_wl_display_create_queue_with_name(display, name)
#define wl_display_prepare_read_queue(display, queue) __dbc_wl_display_prepare_read_queue(display, queue)
#define wl_display_prepare_read(display) __dbc_wl_display_prepare_read(display)
#define wl_display_cancel_read(display) __dbc_wl_display_cancel_read(display)
#define wl_display_read_events(display) __dbc_wl_display_read_events(display)
#define wl_log_set_handler_client(handler) __dbc_wl_log_set_handler_client(handler)
#define wl_display_set_max_buffer_size(display, max_buffer_size) __dbc_wl_display_set_max_buffer_size(display, max_buffer_size)

extern const struct wl_interface* __dbc_wl_display_interface;
extern const struct wl_interface* __dbc_wl_registry_interface;
extern const struct wl_interface* __dbc_wl_callback_interface;
extern const struct wl_interface* __dbc_wl_compositor_interface;
extern const struct wl_interface* __dbc_wl_shm_pool_interface;
extern const struct wl_interface* __dbc_wl_shm_interface;
extern const struct wl_interface* __dbc_wl_buffer_interface;
extern const struct wl_interface* __dbc_wl_data_offer_interface;
extern const struct wl_interface* __dbc_wl_data_source_interface;
extern const struct wl_interface* __dbc_wl_data_device_interface;
extern const struct wl_interface* __dbc_wl_data_device_manager_interface;
extern const struct wl_interface* __dbc_wl_shell_interface;
extern const struct wl_interface* __dbc_wl_shell_surface_interface;
extern const struct wl_interface* __dbc_wl_surface_interface;
extern const struct wl_interface* __dbc_wl_seat_interface;
extern const struct wl_interface* __dbc_wl_pointer_interface;
extern const struct wl_interface* __dbc_wl_keyboard_interface;
extern const struct wl_interface* __dbc_wl_touch_interface;
extern const struct wl_interface* __dbc_wl_output_interface;
extern const struct wl_interface* __dbc_wl_region_interface;
extern const struct wl_interface* __dbc_wl_subcompositor_interface;
extern const struct wl_interface* __dbc_wl_subsurface_interface;

#define wl_display_interface (*__dbc_wl_display_interface)
#define wl_registry_interface (*__dbc_wl_registry_interface)
#define wl_callback_interface (*__dbc_wl_callback_interface)
#define wl_compositor_interface (*__dbc_wl_compositor_interface)
#define wl_shm_pool_interface (*__dbc_wl_shm_pool_interface)
#define wl_shm_interface (*__dbc_wl_shm_interface)
#define wl_buffer_interface (*__dbc_wl_buffer_interface)
#define wl_data_offer_interface (*__dbc_wl_data_offer_interface)
#define wl_data_source_interface (*__dbc_wl_data_source_interface)
#define wl_data_device_interface (*__dbc_wl_data_device_interface)
#define wl_data_device_manager_interface (*__dbc_wl_data_device_manager_interface)
#define wl_shell_interface (*__dbc_wl_shell_interface)
#define wl_shell_surface_interface (*__dbc_wl_shell_surface_interface)
#define wl_surface_interface (*__dbc_wl_surface_interface)
#define wl_seat_interface (*__dbc_wl_seat_interface)
#define wl_pointer_interface (*__dbc_wl_pointer_interface)
#define wl_keyboard_interface (*__dbc_wl_keyboard_interface)
#define wl_touch_interface (*__dbc_wl_touch_interface)
#define wl_output_interface (*__dbc_wl_output_interface)
#define wl_region_interface (*__dbc_wl_region_interface)
#define wl_subcompositor_interface (*__dbc_wl_subcompositor_interface)
#define wl_subsurface_interface (*__dbc_wl_subsurface_interface)
#endif //DBC_LIBRARY_WAYLAND_STATIC
//end block setup

//block protocol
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

#include <wayland-client-protocol.h>

//end block protocol

#endif //DBC_LIBRARY_WAYLAND_PRESENT

ErrorCode dbc_libLoadWayland(void);
void dbc_libUnloadWayland(void);
bool dbc_libIsLoadedWayland(void);
bool dbc_libIsAvailableWayland(void);
DBCLibrary* dbc_libGetRawWayland(void);

#endif //DBC_LIBRARY_WAYLAND_H