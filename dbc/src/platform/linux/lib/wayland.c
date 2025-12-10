#include "dbc/platform/linux/lib/wayland.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"

#if DBC_LIBRARY_WAYLAND_STATIC

ErrorCode dbc_libLoadWayland(void) { return ERR_SUCCESS; }
void dbc_libUnloadWayland(void) { /* NO OP */ }
bool dbc_libIsLoadedWayland(void) { return true; }
bool dbc_libIsAvailableWayland(void) { return true; }

#elif DBC_LIBRARY_WAYLAND_PRESENT

static DBCLibrary libWayland;
static bool isLoaded = false;

static DBCLoaderFunc loader = dbc_librarySymbol;
#define load(name, namestr) if ((code = loader(libWayland, namestr, (void**)&__dbc_##name))) { goto fail; }
PFN_wl_event_queue_destroy __dbc_wl_event_queue_destroy = NULL;
PFN_wl_proxy_marshal_flags __dbc_wl_proxy_marshal_flags = NULL;
PFN_wl_proxy_marshal_array_flags __dbc_wl_proxy_marshal_array_flags = NULL;
PFN_wl_proxy_marshal __dbc_wl_proxy_marshal = NULL;
PFN_wl_proxy_marshal_array __dbc_wl_proxy_marshal_array = NULL;
PFN_wl_proxy_create __dbc_wl_proxy_create = NULL;
PFN_wl_proxy_create_wrapper __dbc_wl_proxy_create_wrapper = NULL;
PFN_wl_proxy_wrapper_destroy __dbc_wl_proxy_wrapper_destroy = NULL;
PFN_wl_proxy_marshal_constructor __dbc_wl_proxy_marshal_constructor = NULL;
PFN_wl_proxy_marshal_constructor_versioned __dbc_wl_proxy_marshal_constructor_versioned = NULL;
PFN_wl_proxy_marshal_array_constructor __dbc_wl_proxy_marshal_array_constructor = NULL;
PFN_wl_proxy_marshal_array_constructor_versioned __dbc_wl_proxy_marshal_array_constructor_versioned = NULL;
PFN_wl_proxy_destroy __dbc_wl_proxy_destroy = NULL;
PFN_wl_proxy_add_listener __dbc_wl_proxy_add_listener = NULL;
PFN_wl_proxy_get_listener __dbc_wl_proxy_get_listener = NULL;
PFN_wl_proxy_add_dispatcher __dbc_wl_proxy_add_dispatcher = NULL;
PFN_wl_proxy_set_user_data __dbc_wl_proxy_set_user_data = NULL;
PFN_wl_proxy_get_user_data __dbc_wl_proxy_get_user_data = NULL;
PFN_wl_proxy_get_version __dbc_wl_proxy_get_version = NULL;
PFN_wl_proxy_get_id __dbc_wl_proxy_get_id = NULL;
PFN_wl_proxy_set_tag __dbc_wl_proxy_set_tag = NULL;
PFN_wl_proxy_get_tag __dbc_wl_proxy_get_tag = NULL;
PFN_wl_proxy_get_class __dbc_wl_proxy_get_class = NULL;
PFN_wl_proxy_get_display __dbc_wl_proxy_get_display = NULL;
PFN_wl_proxy_set_queue __dbc_wl_proxy_set_queue = NULL;
PFN_wl_proxy_get_queue __dbc_wl_proxy_get_queue = NULL;
PFN_wl_event_queue_get_name __dbc_wl_event_queue_get_name = NULL;
PFN_wl_display_connect __dbc_wl_display_connect = NULL;
PFN_wl_display_connect_to_fd __dbc_wl_display_connect_to_fd = NULL;
PFN_wl_display_disconnect __dbc_wl_display_disconnect = NULL;
PFN_wl_display_get_fd __dbc_wl_display_get_fd = NULL;
PFN_wl_display_dispatch __dbc_wl_display_dispatch = NULL;
PFN_wl_display_dispatch_queue __dbc_wl_display_dispatch_queue = NULL;
PFN_wl_display_dispatch_queue_pending __dbc_wl_display_dispatch_queue_pending = NULL;
PFN_wl_display_dispatch_pending __dbc_wl_display_dispatch_pending = NULL;
PFN_wl_display_get_error __dbc_wl_display_get_error = NULL;
PFN_wl_display_get_protocol_error __dbc_wl_display_get_protocol_error = NULL;
PFN_wl_display_flush __dbc_wl_display_flush = NULL;
PFN_wl_display_roundtrip_queue __dbc_wl_display_roundtrip_queue = NULL;
PFN_wl_display_roundtrip __dbc_wl_display_roundtrip = NULL;
PFN_wl_display_create_queue __dbc_wl_display_create_queue = NULL;
PFN_wl_display_create_queue_with_name __dbc_wl_display_create_queue_with_name = NULL;
PFN_wl_display_prepare_read_queue __dbc_wl_display_prepare_read_queue = NULL;
PFN_wl_display_prepare_read __dbc_wl_display_prepare_read = NULL;
PFN_wl_display_cancel_read __dbc_wl_display_cancel_read = NULL;
PFN_wl_display_read_events __dbc_wl_display_read_events = NULL;
PFN_wl_log_set_handler_client __dbc_wl_log_set_handler_client = NULL;
PFN_wl_display_set_max_buffer_size __dbc_wl_display_set_max_buffer_size = NULL;

const struct wl_interface* __dbc_wl_display_interface;
const struct wl_interface* __dbc_wl_registry_interface;
const struct wl_interface* __dbc_wl_callback_interface;
const struct wl_interface* __dbc_wl_compositor_interface;
const struct wl_interface* __dbc_wl_shm_pool_interface;
const struct wl_interface* __dbc_wl_shm_interface;
const struct wl_interface* __dbc_wl_buffer_interface;
const struct wl_interface* __dbc_wl_data_offer_interface;
const struct wl_interface* __dbc_wl_data_source_interface;
const struct wl_interface* __dbc_wl_data_device_interface;
const struct wl_interface* __dbc_wl_data_device_manager_interface;
const struct wl_interface* __dbc_wl_shell_interface;
const struct wl_interface* __dbc_wl_shell_surface_interface;
const struct wl_interface* __dbc_wl_surface_interface;
const struct wl_interface* __dbc_wl_seat_interface;
const struct wl_interface* __dbc_wl_pointer_interface;
const struct wl_interface* __dbc_wl_keyboard_interface;
const struct wl_interface* __dbc_wl_touch_interface;
const struct wl_interface* __dbc_wl_output_interface;
const struct wl_interface* __dbc_wl_region_interface;
const struct wl_interface* __dbc_wl_subcompositor_interface;
const struct wl_interface* __dbc_wl_subsurface_interface;

static ErrorCode loadBlocksetup(void) {
    ErrorCode code = ERR_SUCCESS;
    load(wl_event_queue_destroy, "wl_event_queue_destroy")
    load(wl_proxy_marshal_flags, "wl_proxy_marshal_flags")
    load(wl_proxy_marshal_array_flags, "wl_proxy_marshal_array_flags")
    load(wl_proxy_marshal, "wl_proxy_marshal")
    load(wl_proxy_marshal_array, "wl_proxy_marshal_array")
    load(wl_proxy_create, "wl_proxy_create")
    load(wl_proxy_create_wrapper, "wl_proxy_create_wrapper")
    load(wl_proxy_wrapper_destroy, "wl_proxy_wrapper_destroy")
    load(wl_proxy_marshal_constructor, "wl_proxy_marshal_constructor")
    load(wl_proxy_marshal_constructor_versioned, "wl_proxy_marshal_constructor_versioned")
    load(wl_proxy_marshal_array_constructor, "wl_proxy_marshal_array_constructor")
    load(wl_proxy_marshal_array_constructor_versioned, "wl_proxy_marshal_array_constructor_versioned")
    load(wl_proxy_destroy, "wl_proxy_destroy")
    load(wl_proxy_add_listener, "wl_proxy_add_listener")
    load(wl_proxy_get_listener, "wl_proxy_get_listener")
    load(wl_proxy_add_dispatcher, "wl_proxy_add_dispatcher")
    load(wl_proxy_set_user_data, "wl_proxy_set_user_data")
    load(wl_proxy_get_user_data, "wl_proxy_get_user_data")
    load(wl_proxy_get_version, "wl_proxy_get_version")
    load(wl_proxy_get_id, "wl_proxy_get_id")
    load(wl_proxy_set_tag, "wl_proxy_set_tag")
    load(wl_proxy_get_tag, "wl_proxy_get_tag")
    load(wl_proxy_get_class, "wl_proxy_get_class")
    load(wl_proxy_get_display, "wl_proxy_get_display")
    load(wl_proxy_set_queue, "wl_proxy_set_queue")
    load(wl_proxy_get_queue, "wl_proxy_get_queue")
    load(wl_event_queue_get_name, "wl_event_queue_get_name")
    load(wl_display_connect, "wl_display_connect")
    load(wl_display_connect_to_fd, "wl_display_connect_to_fd")
    load(wl_display_disconnect, "wl_display_disconnect")
    load(wl_display_get_fd, "wl_display_get_fd")
    load(wl_display_dispatch, "wl_display_dispatch")
    load(wl_display_dispatch_queue, "wl_display_dispatch_queue")
    load(wl_display_dispatch_queue_pending, "wl_display_dispatch_queue_pending")
    load(wl_display_dispatch_pending, "wl_display_dispatch_pending")
    load(wl_display_get_error, "wl_display_get_error")
    load(wl_display_get_protocol_error, "wl_display_get_protocol_error")
    load(wl_display_flush, "wl_display_flush")
    load(wl_display_roundtrip_queue, "wl_display_roundtrip_queue")
    load(wl_display_roundtrip, "wl_display_roundtrip")
    load(wl_display_create_queue, "wl_display_create_queue")
    load(wl_display_create_queue_with_name, "wl_display_create_queue_with_name")
    load(wl_display_prepare_read_queue, "wl_display_prepare_read_queue")
    load(wl_display_prepare_read, "wl_display_prepare_read")
    load(wl_display_cancel_read, "wl_display_cancel_read")
    load(wl_display_read_events, "wl_display_read_events")
    load(wl_log_set_handler_client, "wl_log_set_handler_client")
    load(wl_display_set_max_buffer_size, "wl_display_set_max_buffer_size")
    load(wl_display_interface, "wl_display_interface")
    load(wl_registry_interface, "wl_registry_interface")
    load(wl_callback_interface, "wl_callback_interface")
    load(wl_compositor_interface, "wl_compositor_interface")
    load(wl_shm_pool_interface, "wl_shm_pool_interface")
    load(wl_shm_interface, "wl_shm_interface")
    load(wl_buffer_interface, "wl_buffer_interface")
    load(wl_data_offer_interface, "wl_data_offer_interface")
    load(wl_data_source_interface, "wl_data_source_interface")
    load(wl_data_device_interface, "wl_data_device_interface")
    load(wl_data_device_manager_interface, "wl_data_device_manager_interface")
    load(wl_shell_interface, "wl_shell_interface")
    load(wl_shell_surface_interface, "wl_shell_surface_interface")
    load(wl_surface_interface, "wl_surface_interface")
    load(wl_seat_interface, "wl_seat_interface")
    load(wl_pointer_interface, "wl_pointer_interface")
    load(wl_keyboard_interface, "wl_keyboard_interface")
    load(wl_touch_interface, "wl_touch_interface")
    load(wl_output_interface, "wl_output_interface")
    load(wl_region_interface, "wl_region_interface")
    load(wl_subcompositor_interface, "wl_subcompositor_interface")
    load(wl_subsurface_interface, "wl_subsurface_interface")

fail:
    return code;
}

static ErrorCode loadBlockprotocol(void) {
    ErrorCode code = ERR_SUCCESS;

fail:
    return code;
}

ErrorCode dbc_libLoadWayland(void) {
    if (isLoaded) { return ERR_SUCCESS; }

    ErrorCode code = ERR_SUCCESS;
    strbuf path = dbc_strbufStack(4096);

    try(dbc_libraryLocate("libwayland-client.so", &path)) {
        goto end;
    }

    try(dbc_libraryOpen(dbc_strviewFrom(&path), NULL, &libWayland)) {
        goto end;
    }

    try(loadBlocksetup()) { goto end; }
    try(loadBlockprotocol()) { goto end; }

end:
    if (code) {
        DBC_TRACE("Loader reports that Wayland failed to load: {code}", code);
        dbc_libraryClose(libWayland);
        libWayland = NULL;
        return code;
    }

    isLoaded = true;
    return code;
}

void dbc_libUnloadWayland(void) {
    if (isLoaded) {
        dbc_libraryClose(libWayland);
        isLoaded = false;
        libWayland = NULL;
    }
}

bool dbc_libIsLoadedWayland(void) { return isLoaded; }

bool dbc_libIsAvailableWayland(void) {
    strbuf path = dbc_strbufStack(4096);

    ErrorCode code;
    try(dbc_libraryLocate("libwayland-client.so", &path)) { return false; }

    return true;
}

#else

ErrorCode dbc_libLoadWayland(void) { return ERR_COMPILED_WITHOUT_SUPPORT; }
void dbc_libUnloadWayland(void) { /* NO OP */ }
bool dbc_libIsLoadedWayland(void) { return false; }
bool dbc_libIsAvailableWayland(void) { return false; }

#endif