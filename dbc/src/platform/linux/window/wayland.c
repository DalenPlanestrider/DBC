#include "dbc/platform/linux/window/wayland.h"
#include "dbc/core/string.h"
#include "dbc/core/log.h"
#include "dbc/system/os.h"
#include "dbc/platform/linux/system/os.h"
#include "dbc/math/math.h"

#include "dbc/input/keymapping.h"
#include "dbc/input/keyboard.h"
#include "dbc/input/mouse.h"
#include "dbc/input/window.h"

#include <linux/input-event-codes.h>
#include <sys/types.h>

#if DBC_LIBRARY_WAYLAND_PRESENT

static const uint32_t format = WL_SHM_FORMAT_ARGB8888;


// #####################
// # Wayland callbacks #
// #####################

static void dbc_xdgBasePing(void* data, struct xdg_wm_base* xdg_wm_base, uint32_t serial) {
    xdg_wm_base_pong(xdg_wm_base, serial);
}

static const struct xdg_wm_base_listener xdg_wm_base_listener = {
    dbc_xdgBasePing,
};

static void dbc_registryHandleGlobal(void* data, struct wl_registry* registry, uint32_t id, const char* interface, uint32_t version);
static const struct wl_registry_listener registry_listener = {
    dbc_registryHandleGlobal,
    NULL
};



static void dbc_registryHandleGlobal(void* data, struct wl_registry* registry, uint32_t id, const char* interface, uint32_t version) {
    DBCWaylandWindowSystem* self = data;

    if (dbc_strequalCToC(interface, wl_compositor_interface.name)) {
        self->comp = wl_registry_bind(registry, id, &wl_compositor_interface, 1);
    }
    else if (dbc_strequalCToC(interface, wl_shell_interface.name)) {
        self->shell = wl_registry_bind(registry, id, &wl_shell_interface, 1);
    }
    else if (dbc_strequalCToC(interface, xdg_shell.wm_base_interface.name)) {
        self->xdg_wm_base = wl_registry_bind(registry, id, &xdg_wm_base_interface, 1);
        xdg_wm_base_add_listener(self->xdg_wm_base, &xdg_wm_base_listener, NULL);
    }
    else if (dbc_strequalCToC(interface, zxdg_decoration_manager_v1_interface.name)) {
        self->decoration_manager = wl_registry_bind(registry, id, &zxdg_decoration_manager_v1_interface, 1);
    }
    else if (dbc_strequalCToC(interface, wl_shm_interface.name)) {
        self->shm = wl_registry_bind(registry, id, &wl_shm_interface, version);
    }
    else if (dbc_strequalCToC(interface, wl_seat_interface.name)) {
        self->seat = wl_registry_bind(registry, id, &wl_seat_interface, MIN(version, 5));
    }
}


void dbc_wlShellPing(void* data, struct wl_shell_surface* wl_shell_surface, uint32_t serial) {
    wl_shell_surface_pong(wl_shell_surface, serial);
}

void dbc_wlShellConfigure(void* data, struct wl_shell_surface* wl_shell_surface, uint32_t edges, int width, int height) {
}

void dbc_wlShellPopupDone(void* data, struct wl_shell_surface* wl_shell_surface) {

}

struct wl_shell_surface_listener shell_listener = {
    dbc_wlShellPing,
    dbc_wlShellConfigure,
    dbc_wlShellPopupDone
};


void dbc_xdgToplevelWMCapabilities(void* data, struct xdg_toplevel* xdg_toplevel, struct wl_array* capabilities) {

}


void dbc_xdgToplevelConfigureBounds(void* data, struct xdg_toplevel* xdg_toplevel, int32_t width, int32_t height) {

}


void dbc_xdgToplevelClose(void* data, struct xdg_toplevel* xdg_toplevel) {
    DBCWindow* win = data;

    DBCEventWinClose wce = {
        .header = {
            .family = DBC_EVENT_FAMILY_WINDOW,
            .type = DBC_EVENT_WINDOW_CLOSE
        },
        .window = win
    };

    if (dbc_iobusInsert(win->bus, &wce, sizeof(wce)) != ERR_SUCCESS) {
        DBC_WARN("Window close event dropped");
    }
}


ErrorCode dbc_wlWindowSetupShm(DBCWaylandWindow* window, uint32_t format);
void dbc_wlWindowDestroyShm(DBCWaylandWindow* window);

void dbc_xdgToplevelConfigure(void* data, struct xdg_toplevel* xdg_toplevel, int32_t width, int32_t height, struct wl_array* states) {
    DBCWindow* win = (DBCWindow*)data;
    DBCWaylandWindow* wlwin = (DBCWaylandWindow*)win;

    bool containsFull = false;
    uint32_t* state;
    wl_array_for_each(state, states) {
        if (*state == XDG_TOPLEVEL_STATE_FULLSCREEN) {
            containsFull = true;
            break;
        }
    }

    wlwin->fsMode = containsFull ? DBC_FULLSCREEN_FULL : DBC_FULLSCREEN_NONE;

    if (width == 0 || height == 0) {
        // If this is the initial configure, we've already
        // set the window's width/height to what we want,
        // so later code will handle actually making it visible
    }
    else if (win->width != (uint32_t)width || win->height != (uint32_t)height) {

        win->width = width;
        win->height = height;

        if (win->vtable.renderResize) {
            ErrorCode code;
            if ((code = win->vtable.renderResize(win)) != ERR_SUCCESS) {
                DBC_WARN("Renderer didn't accept resize: {code}", code);
            }
        }
        /* Neat idea, would require explicit sync on this to make it work
        else {
            dbc_wlWindowDestroyShm((DBCWaylandWindow*)win);
            dbc_wlWindowSetupShm((DBCWaylandWindow*)win, format);
        }
        */

        DBCEventWinResize wre = {
            .header = {
                .family = DBC_EVENT_FAMILY_WINDOW,
                .type = DBC_EVENT_WINDOW_RESIZE
            },
            .width = width,
            .height = height,
            .window = win
        };


        if (dbc_iobusInsert(win->bus, &wre, sizeof(wre)) != ERR_SUCCESS) {
            DBC_WARN("Window event dropped");
        }
    }
}


void dbc_xdgSurfaceConfigure(void* data, struct xdg_surface* xdg_surface, uint32_t serial) {
    xdg_surface_ack_configure(xdg_surface, serial);
}

struct xdg_surface_listener xdg_surface_listener = {
    dbc_xdgSurfaceConfigure,
};

struct xdg_toplevel_listener xdg_toplevel_listener = {
    dbc_xdgToplevelConfigure,
    dbc_xdgToplevelClose,
    dbc_xdgToplevelConfigureBounds,
    dbc_xdgToplevelWMCapabilities
};


static void pointer_enter(void* data, struct wl_pointer* pointer, uint32_t serial, struct wl_surface* surface, wl_fixed_t sx, wl_fixed_t sy) {
    DBCWaylandWindowSystem* system = data;

    for(size_t i = 0; i < system->maxWindows; i++) {
        if (system->windowUsed[i] && system->windows[i].surf == surface) {
            system->currentMouseWindow = &system->windows[i];
            break;
        }
    }

    DBCWaylandWindow* win = system->currentMouseWindow;
    if (!win) { return; }
    //DBC_ASSERT(win, "Invalid state: current mouse window is null after a cursor enter");

    win->mousex = wl_fixed_to_double(sx);
    win->mousey = wl_fixed_to_double(sy);

    DBCEventWinCursorEnter wce = {
        .header = {
            .family = DBC_EVENT_FAMILY_WINDOW,
            .type = DBC_EVENT_WINDOW_CURSOR_ENTER
        },
        .window = (DBCWindow*)win,
        .x = (uint32_t)win->mousex,
        .y = (uint32_t)win->mousey
    };

    dbc_iobusInsert(win->base.bus, &wce, sizeof(wce));
}

static void pointer_exit(void* data, struct wl_pointer* pointer, uint32_t serial, struct wl_surface* surface) {
    DBCWaylandWindowSystem* system = data;
    DBCWaylandWindow* win = system->currentMouseWindow;

    if (!win) { return; }

    DBCEventWinCursorLeave wce = {
        .header = {
            .family = DBC_EVENT_FAMILY_WINDOW,
            .type = DBC_EVENT_WINDOW_CURSOR_LEAVE
        },
        .window = (DBCWindow*)win
    };

    dbc_iobusInsert(win->base.bus, &wce, sizeof(wce));

    system->currentMouseWindow = NULL;
}

static void pointer_motion(void* data, struct wl_pointer* pointer, uint32_t time, wl_fixed_t sx, wl_fixed_t sy) {
    DBCWaylandWindowSystem* system = data;
    DBCWaylandWindow* win = system->currentMouseWindow;

    if (!win) { return; }

    win->mousex = wl_fixed_to_double(sx);
    win->mousey = wl_fixed_to_double(sy);

    DBCEventMouseMove mme = {
        .header = {
            .family = DBC_EVENT_FAMILY_MOUSE,
            .type = DBC_EVENT_MOUSE_MOVE
        },
        .x = (uint32_t)win->mousex,
        .y = (uint32_t)win->mousey
    };

    dbc_iobusInsert(win->base.bus, &mme, sizeof(mme));
}

static uint32_t waylandButtonToDBCButton(uint32_t button) {
    switch(button) {
        case BTN_LEFT: return DBC_MOUSE_BUTTON_LEFT;
        case BTN_RIGHT: return DBC_MOUSE_BUTTON_RIGHT;
        case BTN_MIDDLE: return DBC_MOUSE_BUTTON_CENTER;
        case 275: return DBC_MOUSE_BUTTON_BACKWARD;
        case 276: return DBC_MOUSE_BUTTON_FORWARD;
        default: return DBC_MOUSE_AXIS_NONE;
    }
}

static void pointer_button(void* data, struct wl_pointer* pointer, uint32_t serial, uint32_t time, uint32_t button, uint32_t state) {
    DBCWaylandWindowSystem* system = data;
    DBCWaylandWindow* win = system->currentMouseWindow;

    if (!win) { return; }

    if (state) {
        DBCEventMouseButtonPress bpe = {
            .header = {
                .family = DBC_EVENT_FAMILY_MOUSE,
                .type = DBC_EVENT_MOUSE_BUTTON_PRESS
            },
            .button = {
                .raw = button,
                .logical = waylandButtonToDBCButton(button)
            },
            .x = (uint32_t)win->mousex,
            .y = (uint32_t)win->mousey
        };

        dbc_iobusInsert(win->base.bus, &bpe, sizeof(bpe));
    }
    else {
        DBCEventMouseButtonPress bre = {
            .header = {
                .family = DBC_EVENT_FAMILY_MOUSE,
                .type = DBC_EVENT_MOUSE_BUTTON_RELEASE
            },
            .button = {
                .raw = button,
                .logical = waylandButtonToDBCButton(button)
            },
            .x = (uint32_t)win->mousex,
            .y = (uint32_t)win->mousey
        };

        dbc_iobusInsert(win->base.bus, &bre, sizeof(bre));
    }
}

static void pointer_axis(void* data, struct wl_pointer* wl_pointer, uint time, uint axis, wl_fixed_t value) {
}

static void pointer_frame(void* data, struct wl_pointer* wl_pointer) { }
static void pointer_axis_source(void* data, struct wl_pointer* wl_pointer, uint axis_source) { }
static void pointer_axis_stop(void* data, struct wl_pointer* wl_pointer, uint time, uint axis) { }
static void pointer_axis_discrete(void* data, struct wl_pointer* wl_pointer, uint axis, int discrete) {
    DBCWaylandWindowSystem* system = data;
    DBCWaylandWindow* win = system->currentMouseWindow;

    if (!win) { return; }

    //double scrollAmount = -wl_fixed_to_double(value);
    DBCEventMouseScroll mse = {
        .header = {
            .family = DBC_EVENT_FAMILY_MOUSE,
            .type = DBC_EVENT_MOUSE_SCROLL
        },
        .axis = {
            .raw = axis,
            .logical = DBC_MOUSE_AXIS_NONE,
            .value = -1.0f * discrete //scrollAmount
        }
    };


    if (axis == WL_POINTER_AXIS_VERTICAL_SCROLL) {
        mse.axis.logical = DBC_MOUSE_AXIS_SCROLL_VERTICAL;
    }
    else if (axis == WL_POINTER_AXIS_HORIZONTAL_SCROLL) {
        mse.axis.logical = DBC_MOUSE_AXIS_SCROLL_HORIZONTAL;
    }

    dbc_iobusInsert(win->base.bus, &mse, sizeof(mse));
}

static const struct wl_pointer_listener pointer_listener = {
    .enter = pointer_enter,
    .leave = pointer_exit,
    .motion = pointer_motion,
    .button = pointer_button,
    .axis = pointer_axis,
    .frame = pointer_frame,
    .axis_source = pointer_axis_source,
    .axis_discrete = pointer_axis_discrete,
    .axis_stop = pointer_axis_stop,
};



void keyboard_action(void* data, struct wl_keyboard* wl_keyboard, uint32_t serial, uint32_t time, uint32_t key, uint32_t state) {
    DBCWaylandWindowSystem* system = data;
    DBCWaylandWindow* win = system->currentKeyboardWindow;

    if (!win) { return; }

    if (state) {
        DBCEventKeyPress kpe = {
            .header = {
                .family = DBC_EVENT_FAMILY_KEYBOARD,
                .type = DBC_EVENT_KEY_PRESS
            },
            .scancode = key,
            .keycode = dbc_scancodeToKeycode(key)
        };

        dbc_iobusInsert(win->base.bus, &kpe, sizeof(kpe));
    }
    else {
        DBCEventKeyPress kre = {
            .header = {
                .family = DBC_EVENT_FAMILY_KEYBOARD,
                .type = DBC_EVENT_KEY_RELEASE
            },
            .scancode = key,
            .keycode = dbc_scancodeToKeycode(key)
        };

        dbc_iobusInsert(win->base.bus, &kre, sizeof(kre));
    }
}

void keyboard_keymap(void *data, struct wl_keyboard *wl_keyboard, uint32_t format, int32_t fd, uint32_t size) {}

void keyboard_enter(void *data, struct wl_keyboard *wl_keyboard, uint32_t serial, struct wl_surface *surface, struct wl_array *keys) {
    DBCWaylandWindowSystem* system = data;

    for(size_t i = 0; i < system->maxWindows; i++) {
        if (system->windowUsed[i] && system->windows[i].surf == surface) {
            system->currentKeyboardWindow = &system->windows[i];
            break;
        }
    }
}

void keyboard_leave(void *data, struct wl_keyboard *wl_keyboard, uint32_t serial, struct wl_surface *surface) {
    DBCWaylandWindowSystem* system = data;
    system->currentKeyboardWindow = NULL;
}

void keyboard_modifiers(void *data, struct wl_keyboard *wl_keyboard, uint32_t serial, uint32_t mods_depressed, uint32_t mods_latched, uint32_t mods_locked, uint32_t group) {}

void keyboard_repeat_info(void *data, struct wl_keyboard *wl_keyboard, int32_t rate, int32_t delay) {}

static const struct wl_keyboard_listener keyboard_listener = {
    .enter = keyboard_enter,
    .leave = keyboard_leave,
    .keymap = keyboard_keymap,
    .modifiers = keyboard_modifiers,
    .repeat_info = keyboard_repeat_info,
    .key = keyboard_action
};

// ##################
// # Window methods #
// ##################


void dbc_wlWindowPoll(DBCIOBusSource* self, DBCIOBus* bus) {
    DBCWaylandWindow* window = (DBCWaylandWindow*)self->user;
    DBCWaylandWindowSystem* system = (DBCWaylandWindowSystem*)window->base.parent;

    while(wl_display_prepare_read(system->dpy) != 0) {
        wl_display_dispatch_pending(system->dpy);
    }

    wl_display_flush(system->dpy);

    int res = 0;

    struct pollfd fds[1];

    fds[0].fd = wl_display_get_fd(system->dpy);
    fds[0].events = POLLIN;

    if ((res = poll(fds, 1, 0)) > 0) {
        wl_display_read_events(system->dpy);
        wl_display_dispatch_pending(system->dpy);
    }
    else {
        wl_display_cancel_read(system->dpy);
    }

    wl_display_flush(system->dpy);
}

ErrorCode dbc_wlWindowProperty(DBCWindow* w, uint32_t property, uint32_t action, ...){
    DBCWaylandWindow* window = (DBCWaylandWindow*)w;
    DBCWaylandWindowSystem* sys = (DBCWaylandWindowSystem*)window->base.parent;

    va_list args;
    va_start(args, action);

    ErrorCode code;

    switch(property) {
        case DBC_WIN_PROPERTY_DECORATED:
        switch(action) {
            case DBC_WIN_PROPERTY_GET:
                *va_arg(args, bool*) = window->isDecorated;
                code = ERR_SUCCESS;
                break;
            case DBC_WIN_PROPERTY_SET:
                if (va_arg(args, int)) {
                    window->isDecorated = true;
                    zxdg_toplevel_decoration_v1_set_mode(window->zxdg_toplevel_decoration, ZXDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE);
                }
                else {
                    window->isDecorated = false;
                    zxdg_toplevel_decoration_v1_set_mode(window->zxdg_toplevel_decoration, ZXDG_TOPLEVEL_DECORATION_V1_MODE_CLIENT_SIDE);
                }

                wl_surface_commit(window->surf);
                wl_display_roundtrip(sys->dpy);
                code = ERR_SUCCESS;
                break;
            case DBC_WIN_PROPERTY_QUERY:
                code = ERR_SUCCESS;
                break;
            default:
                code = ERR_ILLEGAL_PARAMS;
                break;
        }
        case DBC_WIN_PROPERTY_RESIZABLE:
        switch(action) {
            case DBC_WIN_PROPERTY_QUERY:
                if (window->shm.active || !window->base.renderData) {
                    code = ERR_INVALID_STATE;
                }
                else { code = ERR_SUCCESS; }
                break;
            default:
                code = ERR_NOT_IMPLEMENTED;
        }
        break;
        case DBC_WIN_PROPERTY_FULLSCREEN:
        switch(action) {
            case DBC_WIN_PROPERTY_QUERY:
                return ERR_SUCCESS;
            case DBC_WIN_PROPERTY_GET: {
                *va_arg(args, DBCFullscreenMode*) = window->fsMode;
                break;
            }
            case DBC_WIN_PROPERTY_SET: {
                DBCFullscreenMode mode = va_arg(args, DBCFullscreenMode);
                if (mode != window->fsMode) {
                    if (mode == DBC_FULLSCREEN_FULL) {
                        xdg_toplevel_set_fullscreen(window->xdg_toplevel, NULL);
                    }
                    else if (mode == DBC_FULLSCREEN_NONE) {
                        xdg_toplevel_unset_fullscreen(window->xdg_toplevel);
                    }
                    else {
                        code = ERR_NOT_SUPPORTED;
                    }
                }
                break;
            }
        }
        break;

        default:
            code = ERR_NOT_IMPLEMENTED;
            break;
    }

    va_end(args);
    return code;
}

ErrorCode dbc_wlWindowSetupShm(DBCWaylandWindow* window, uint32_t format) {
    DBCWaylandWindowSystem* system = (DBCWaylandWindowSystem*)window->base.parent;

    uint32_t stride = window->base.width * 4;
    uint32_t size = stride * window->base.height;

    char name[128] = {0};
    dbc_format(name, sizeof(name) - 1, "/wl-{int}-{void*}", getpid(), window);
    static_assert(sizeof(pid_t) == sizeof(int), "Invalid pid_t for dbc_wlWindowSetupShm");

    window->shm.fd = shm_open(name, O_RDWR | O_CREAT | O_EXCL, 0600);
    if (window->shm.fd == -1) {
        return ERR_SYSCALL_FAIL;
    }

    shm_unlink(name);

    if (ftruncate(window->shm.fd, size) == -1) {
        close(window->shm.fd);
        return ERR_SYSCALL_FAIL;
    }

    window->shm.data = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, window->shm.fd, 0);
    if (window->shm.data == MAP_FAILED) {
        close(window->shm.fd);
        return ERR_SYSCALL_FAIL;
    }

    struct wl_shm_pool* pool = wl_shm_create_pool(system->shm, window->shm.fd, size);
    window->shm.buffer = wl_shm_pool_create_buffer(pool, 0, window->base.width, window->base.height, stride, format);

    wl_shm_pool_destroy(pool);

    wl_surface_attach(window->surf, window->shm.buffer, 0, 0);
    wl_surface_commit(window->surf);

    window->shm.active = true;
    window->shm.width = window->base.width;
    window->shm.height = window->base.height;

    return ERR_SUCCESS;
}

void dbc_wlWindowDestroyShm(DBCWaylandWindow* window) {
    uint32_t stride = window->shm.width * 4;
    uint32_t size = stride * window->shm.height;

    munmap(window->shm.data, size);
    close(window->shm.fd);
    wl_buffer_destroy(window->shm.buffer);

    window->shm.active = false;
}







// ##################
// # System methods #
// ##################


ErrorCode dbc_wlSystemInit(DBCWindowSystem* s, DBCWindowSystemContext* nullable ctx) {
    DBCWaylandWindowSystem* self = (DBCWaylandWindowSystem*)s;

    if (self->dpy) { return ERR_ALREADY_INIT; }

    ErrorCode code;

    if (!dbc_libIsLoadedWayland()) {
        if ((code = dbc_libLoadWayland()) != ERR_SUCCESS) {
            return code;
        }
    }

    if ((code = dbc_xdgShellInit())) { return code; }
    if ((code = dbc_xdgDecoInit())) { return code; }

    const char* wldisplay = dbc_getEnv("WAYLAND_DISPLAY");
    if (!wldisplay) { return ERR_BAD_ENVIRON; }

    self->dpy = wl_display_connect(NULL);
    if (!self->dpy) { return ERR_SYSCALL_FAIL; }

    self->registry = wl_display_get_registry(self->dpy);
    wl_registry_add_listener(self->registry, &registry_listener, self);

    static const size_t WL_ROUNDTRIP_COUNT = 3;

    for(size_t i = 0; i < WL_ROUNDTRIP_COUNT; i++) {
        int ret;
        if ((ret = wl_display_roundtrip(self->dpy)) == -1) {
            DBC_WARN("Wayland roundtrip failed");
        }
    }

    if (!self->comp) {
        return ERR_SYSCALL_FAIL;
    }

    if (!self->shell && !self->xdg_wm_base) {
        return ERR_SYSCALL_FAIL;
    }

    if (self->seat) {
        self->pointer = wl_seat_get_pointer(self->seat);
        wl_pointer_add_listener(self->pointer, &pointer_listener, self);

        self->keyboard =  wl_seat_get_keyboard(self->seat);
        wl_keyboard_add_listener(self->keyboard, &keyboard_listener, self);
    }

    DBC_VERBOSE("Wayland display version: {uint32_t}", wl_display_get_version(self->dpy));
    DBC_VERBOSE("Wayland protocol version: {int}", wl_display_interface.version);

    return ERR_SUCCESS;
}

void dbc_wlSystemDeinit(DBCWindowSystem* s) {
    DBCWaylandWindowSystem* self = (DBCWaylandWindowSystem*)s;

    for(size_t i = 0; i < self->maxWindows; i++) {
        if (self->windowUsed[i]) {
            self->base.vtable.windowDestroy((DBCWindowSystem*)self, (DBCWindow*)&self->windows[i]);
        }
    }

    dbc_free(self->base.allocator, self->windows);
    dbc_free(self->base.allocator, self->windowUsed);

    if (self->pointer) {
        wl_pointer_destroy(self->pointer);
        self->pointer = NULL;
    }

    if (self->seat) {
        wl_seat_destroy(self->seat);
    }

    if (self->decoration_manager) {
        zxdg_decoration_manager_v1_destroy(self->decoration_manager);
    }

    if (self->xdg_wm_base) {
        xdg_wm_base_destroy(self->xdg_wm_base);
    }

    if (self->shm) {
        wl_shm_destroy(self->shm);
    }

    if (self->shell) {
        wl_shell_destroy(self->shell);
    }

    if (self->comp) {
        wl_compositor_destroy(self->comp);
    }

    if (self->registry) {
        wl_registry_destroy(self->registry);
    }

    if (self->dpy) {
        wl_display_disconnect(self->dpy);
    }
}

DBCOptWindow dbc_wlSystemWindowCreate(DBCWindowSystem* s, DBCWindowContext* nullable ctx) {
    DBCWaylandWindowSystem* self = (DBCWaylandWindowSystem*)s;

    const char* title = ctx && ctx->title ? ctx->title : "DBC Window";
    uint32_t width = ctx && ctx->width > 0 ? ctx->width : 800;
    uint32_t height = ctx && ctx->height > 0 ? ctx->height : 600;
    bool shouldDeco = ctx ? !ctx->noDecorations : true;

    DBCWaylandWindow* chosen = NULL;
    size_t i = 0;

    ErrorCode code;

    for(; i < self->maxWindows; i++) {
        if (!self->windowUsed[i]) {
            chosen = &self->windows[i];
            break;
        }
    }

    if (chosen == NULL) {
        return (DBCOptWindow){
            .code = ERR_INSUFFICIENT_SPACE
        };
    }

    chosen->base.parent = s;

    chosen->base.bus = dbc_iobusInit(self->base.allocator);

    chosen->base.vtable = (DBCWindowVtable){
        .property = dbc_wlWindowProperty
    };

    DBCIOBusSource src = {
        .poll = dbc_wlWindowPoll,
        .user = chosen,
        .filter = DBC_EVENT_FAMILY_ALL
    };

    try(dbc_iobusAddSource(chosen->base.bus, &src)) {
        s->vtable.windowDestroy(s, (DBCWindow*)chosen);
        return (DBCOptWindow){ .code = code };
    }

    chosen->base.width = width;
    chosen->base.height = height;

    chosen->surf = wl_compositor_create_surface(self->comp);

    if (self->xdg_wm_base) {
        chosen->xdg_surface = xdg_wm_base_get_xdg_surface(self->xdg_wm_base, chosen->surf);
        chosen->xdg_toplevel = xdg_surface_get_toplevel(chosen->xdg_surface);
        xdg_toplevel_set_title(chosen->xdg_toplevel, title);
        xdg_surface_add_listener(chosen->xdg_surface, &xdg_surface_listener, chosen);
        xdg_toplevel_add_listener(chosen->xdg_toplevel, &xdg_toplevel_listener, chosen);

        if (self->decoration_manager) {
            chosen->zxdg_toplevel_decoration = zxdg_decoration_manager_v1_get_toplevel_decoration(self->decoration_manager, chosen->xdg_toplevel);
        }
    }
    else {
        chosen->shell_surf = wl_shell_get_shell_surface(self->shell, chosen->surf);
        wl_shell_surface_set_toplevel(chosen->shell_surf);
        wl_shell_surface_add_listener(chosen->shell_surf, &shell_listener, chosen);
    }

    if (shouldDeco) {
        dbc_windowDecorationsSet((DBCWindow*)chosen, shouldDeco);
    }

    wl_surface_commit(chosen->surf);


    DBCFullscreenMode mode = ctx ? ctx->fullscreen : DBC_FULLSCREEN_NONE;

    if (mode != DBC_FULLSCREEN_NONE) {
        dbc_windowFullscreenSet((DBCWindow*)chosen, mode);
    }

    code = dbc_wlWindowSetupShm(chosen, format);
    if (code) {
        self->base.vtable.windowDestroy((DBCWindowSystem*)self, (DBCWindow*)chosen);
        return (DBCOptWindow){ .code = code };
    }

    chosen->base.windowID = (uint32_t)i;
    self->windowUsed[i] = true;

    return (DBCOptWindow){
        .valid = true,
        .window = (DBCWindow*)chosen
    };
}

void dbc_wlSystemWindowDestroy(DBCWindowSystem* s, DBCWindow* window) {
    DBCWaylandWindowSystem* self = (DBCWaylandWindowSystem*)s;

    DBCWaylandWindow* wlwindow = &self->windows[window->windowID];

    DBC_ASSERT((DBCWindow*)wlwindow == window, "Tried to destroy window from wrong windowing system");

    dbc_iobusDeinit(window->bus);

    self->windowUsed[window->windowID] = false;
    DBCWaylandWindow* wlwin = (DBCWaylandWindow*)window;

    if (wlwin->shm.active) {
        dbc_wlWindowDestroyShm(wlwin);
    }

    if (wlwin->zxdg_toplevel_decoration) {
        zxdg_toplevel_decoration_v1_destroy(wlwin->zxdg_toplevel_decoration);
        wlwin->zxdg_toplevel_decoration = NULL;
    }

    if (wlwin->xdg_toplevel) {
        xdg_toplevel_destroy(wlwin->xdg_toplevel);
        wlwin->xdg_toplevel = NULL;
    }

    if (wlwin->xdg_surface) {
        xdg_surface_destroy(wlwin->xdg_surface);
        wlwin->xdg_surface = NULL;
    }

    if (wlwin->shell_surf) {
        wl_shell_surface_destroy(wlwin->shell_surf);
        wlwin->shell_surf = NULL;
    }

    if (wlwin->surf) {
        wl_surface_destroy(wlwin->surf);
        wlwin->surf = NULL;
    }

    wl_display_roundtrip(self->dpy);
}

ErrorCode dbc_wlSupported() {
    if (dbc_libIsAvailableWayland()) {
        const char* wldisplay = dbc_getEnv("WAYLAND_DISPLAY");
        if (!wldisplay) { return ERR_BAD_ENVIRON; }

        return ERR_SUCCESS;
    }

    return ERR_BAD_ENVIRON;
}

DBCWindowSystem* dbc_wlSystemCreate(DBCAllocator* allocator, DBCWindowSystemContext* ctx) {
    DBC_ASSERT(dbc_notScratch(allocator), "It is illegal to pass the scratch allocator into functions");

    DBCWaylandWindowSystem* wlsys = dbc_alloc(allocator, sizeof(DBCWaylandWindowSystem));
    if (!wlsys) { return NULL; }

    DBCWaylandWindow* windowArray = dbc_alloc(allocator, sizeof(DBCWaylandWindow) * ctx->maxWindows);
    if (!windowArray) {
        dbc_free(allocator, wlsys);
        return NULL;
    }

    bool* windowUsed = dbc_alloc(allocator, sizeof(bool) * ctx->maxWindows);
    if (!windowUsed) {
        dbc_free(allocator, wlsys);
        dbc_free(allocator, windowArray);
        return NULL;
    }

    memset(wlsys, 0, sizeof(*wlsys));
    memset(windowArray, 0, sizeof(DBCWaylandWindow) * ctx->maxWindows);
    memset(windowUsed, 0, sizeof(bool) * ctx->maxWindows);


    wlsys->base.allocator = allocator;
    wlsys->base.api = DBC_WINDOWAPI_WAYLAND;
    wlsys->maxWindows = ctx->maxWindows;
    wlsys->maxEvents = ctx->maxEvents;

    wlsys->windows = windowArray;
    wlsys->windowUsed = windowUsed;

    wlsys->base.vtable = (DBCWindowSystemVtable){
        .init = dbc_wlSystemInit,
        .deinit = dbc_wlSystemDeinit,
        .windowCreate = dbc_wlSystemWindowCreate,
        .windowDestroy = dbc_wlSystemWindowDestroy
    };

    return (DBCWindowSystem*)wlsys;
}
#endif

#if 0

WLEnvironment wlenv;

static void dbc_xdgBasePing(void* data, struct xdg_wm_base* xdg_wm_base, uint32_t serial) {
    xdg_wm_base_pong(xdg_wm_base, serial);
}

static const struct xdg_wm_base_listener xdg_wm_base_listener = {
    dbc_xdgBasePing,
};

static void dbc_registryHandleGlobal(void* data, struct wl_registry* registry, uint32_t id, const char* interface, uint32_t version);
static const struct wl_registry_listener registry_listener = {
    dbc_registryHandleGlobal,
    NULL
};



static void dbc_registryHandleGlobal(void* data, struct wl_registry* registry, uint32_t id, const char* interface, uint32_t version) {
    if (dbc_strequalCToC(interface, wl_compositor_interface.name)) {
        wlenv.comp = wl_registry_bind(registry, id, &wl_compositor_interface, 1);
    }
    else if (dbc_strequalCToC(interface, wl_shell_interface.name)) {
        wlenv.shell = wl_registry_bind(registry, id, &wl_shell_interface, 1);
    }
    else if (dbc_strequalCToC(interface, xdg_shell.wm_base_interface.name)) {
        wlenv.xdg_wm_base = wl_registry_bind(registry, id, &xdg_wm_base_interface, 1);
        xdg_wm_base_add_listener(wlenv.xdg_wm_base, &xdg_wm_base_listener, NULL);
    }
    else if (dbc_strequalCToC(interface, zxdg_decoration_manager_v1_interface.name)) {
        wlenv.decoration_manager = wl_registry_bind(registry, id, &zxdg_decoration_manager_v1_interface, 1);
    }
}

/** Initialize any non-window-specific state needed by the library at large */
ErrorCode dbc_wlRuntimeInit() {
    if (wlenv.dpy) { return ERR_INVALID_STATE; }

    ErrorCode code;

    if (!dbc_libIsLoadedWayland()) {
        if ((code = dbc_libLoadWayland()) != ERR_SUCCESS) {
            return code;
        }
    }

    if ((code = dbc_xdgShellInit())) { return code; }
    if ((code = dbc_xdgDecoInit())) { return code; }

    const char* wldisplay = dbc_getEnv("WAYLAND_DISPLAY");
    if (!wldisplay) { return ERR_BAD_ENVIRON; }

    wlenv.dpy = wl_display_connect(NULL);
    if (!wlenv.dpy) { return ERR_SYSCALL_FAIL; }

    wlenv.registry = wl_display_get_registry(wlenv.dpy);
    wl_registry_add_listener(wlenv.registry, &registry_listener, NULL);

    static const size_t WL_ROUNDTRIP_COUNT = 3;

    for(size_t i = 0; i < WL_ROUNDTRIP_COUNT; i++) {
        int ret;
        if ((ret = wl_display_roundtrip(wlenv.dpy)) == -1) {
            DBC_WARN("Wayland roundtrip failed");
        }
    }

    if (!wlenv.comp) {
        return ERR_SYSCALL_FAIL;
    }

    if (!wlenv.shell && !wlenv.xdg_wm_base) {
        return ERR_SYSCALL_FAIL;
    }


    DBC_VERBOSE("Wayland display version: {uint32_t}", wl_display_get_version(wlenv.dpy));
    DBC_VERBOSE("Wayland protocol version: {int}", wl_display_interface.version);

    return ERR_SUCCESS;
}

void dbc_wlRuntimeDeinit() {
    if (!wlenv.dpy) { return; }

    wl_display_disconnect(wlenv.dpy);
    memset(&wlenv, 0, sizeof(wlenv));
}


void dbc_xdgToplevelWMCapabilities(void* data, struct xdg_toplevel* xdg_toplevel, struct wl_array* capabilities) {

}


void dbc_xdgToplevelConfigureBounds(void* data, struct xdg_toplevel* xdg_toplevel, int32_t width, int32_t height) {

}


void dbc_xdgToplevelClose(void* data, struct xdg_toplevel* xdg_toplevel) {
    DBCWinEv event;
    event.type = DBC_EVENT_CLOSE;

    if (dbc_windowInsertEvent((DBCOptWindow*)data, &event) != ERR_SUCCESS) {
        DBC_WARN("Window event dropped");
    }
}


void dbc_xdgToplevelConfigure(void* data, struct xdg_toplevel* xdg_toplevel, int32_t width, int32_t height, struct wl_array* states) {
    DBCOptWindow* win = (DBCOptWindow*)data;

    if (width == 0 || height == 0) {
        // If this is the initial configure, we've already
        // set the window's width/height to what we want,
        // so later code will handle actually making it visible
    }
    else if (win->width != (uint32_t)width || win->height != (uint32_t)height) {

        win->width = width;
        win->height = height;

        if (win->vtable.renderResize) {
            ErrorCode code;
            if ((code = win->vtable.renderResize(win)) != ERR_SUCCESS) {
                DBC_WARN("Renderer didn't accept resize: {code}", code);
            }
        }

        DBCWinEv event;
        event.type = DBC_EVENT_RESIZE;
        event.event.winResize.w = width;
        event.event.winResize.h = height;

        if (dbc_windowInsertEvent(win, &event) != ERR_SUCCESS) {
            DBC_WARN("Window event dropped");
        }
    }
}


void dbc_xdgSurfaceConfigure(void* data, struct xdg_surface* xdg_surface, uint32_t serial) {
    xdg_surface_ack_configure(xdg_surface, serial);
}

struct xdg_surface_listener xdg_surface_listener = {
    dbc_xdgSurfaceConfigure,
};

struct xdg_toplevel_listener xdg_toplevel_listener = {
    dbc_xdgToplevelConfigure,
    dbc_xdgToplevelClose,
    dbc_xdgToplevelConfigureBounds,
    dbc_xdgToplevelWMCapabilities
};

void dbc_wlShellPing(void* data, struct wl_shell_surface* wl_shell_surface, uint32_t serial) {
    wl_shell_surface_pong(wl_shell_surface, serial);
}

void dbc_wlShellConfigure(void* data, struct wl_shell_surface* wl_shell_surface, uint32_t edges, int width, int height) {
}

void dbc_wlShellPopupDone(void* data, struct wl_shell_surface* wl_shell_surface) {

}

struct wl_shell_surface_listener shell_listener = {
    dbc_wlShellPing,
    dbc_wlShellConfigure,
    dbc_wlShellPopupDone
};

static ErrorCode __dbc_windowWLPoll(DBCOptWindow* window) {
    PARAM_CHECK(window,
        return ERR_ILLEGAL_PARAMS;
    )

    if (!window->valid) { return ERR_OPT_INVALID; }
    if (!wlenv.dpy) { return ERR_INVALID_STATE; }

    WLWindow* win = (WLWindow*) window;

    while(wl_display_prepare_read(wlenv.dpy) != 0) {
        wl_display_dispatch_pending(wlenv.dpy);
    }

    wl_display_flush(wlenv.dpy);

    int res = 0;

    struct pollfd fds[1];

    fds[0].fd = wl_display_get_fd(wlenv.dpy);
    fds[0].events = POLLIN;

    if (poll(fds, 1, 0) > 0) {
        wl_display_read_events(wlenv.dpy);
        wl_display_dispatch_pending(wlenv.dpy);
    }
    else {
        wl_display_cancel_read(wlenv.dpy);
    }

    wl_display_flush(wlenv.dpy);

    return res == -1 ? ERR_SYSCALL_FAIL : ERR_SUCCESS;
}

static void __dbc_windowWLDeinit(DBCOptWindow* window) {
    WLWindow* wlwin = (WLWindow*)window;

    if (wlwin->zxdg_toplevel_decoration) {
        zxdg_toplevel_decoration_v1_destroy(wlwin->zxdg_toplevel_decoration);
    }

    if (wlwin->xdg_toplevel) {
        xdg_toplevel_destroy(wlwin->xdg_toplevel);
    }

    if (wlwin->xdg_surface) {
        xdg_surface_destroy(wlwin->xdg_surface);
    }

    if (wlwin->shell_surf) {
        wl_shell_surface_destroy(wlwin->shell_surf);
    }

    if (wlwin->surf) {
        wl_surface_destroy(wlwin->surf);
    }

    wlwin->xdg_toplevel = NULL;
    wlwin->xdg_surface = NULL;
    wlwin->shell_surf = NULL;
    wlwin->surf = NULL;
}

static ErrorCode __dbc_windowWLProperty(DBCOptWindow* window, uint32_t property, uint32_t action, ...) {
    va_list args;
    va_start(args, action);

    WLWindow* win = (WLWindow*)window;

    switch(property) {
        case DBC_WIN_PROPERTY_FULLSCREEN:
            switch(action) {
                case DBC_WIN_PROPERTY_SET:
                    switch(va_arg(args, DBCFullscreenMode)) {
                        case DBC_FULLSCREEN_NONE:
                            win->fsMode = DBC_FULLSCREEN_NONE;
                            xdg_toplevel_unset_fullscreen(win->xdg_toplevel);
                            return ERR_SUCCESS;
                        case DBC_FULLSCREEN_BORDERLESS:
                        case DBC_FULLSCREEN_FULL:
                            win->fsMode = DBC_FULLSCREEN_FULL;
                            xdg_toplevel_set_fullscreen(win->xdg_toplevel, NULL);
                            return ERR_SUCCESS;
                        case DBC_FULLSCREEN_PIC_IN_PIC:
                            return ERR_NOT_SUPPORTED;
                        default:
                            return ERR_ILLEGAL_PARAMS;
                    }
                    return ERR_SUCCESS;
                case DBC_WIN_PROPERTY_GET:
                    *va_arg(args, DBCFullscreenMode*) = win->fsMode;
                    return ERR_SUCCESS;
                case DBC_WIN_PROPERTY_QUERY:
                    return ERR_SUCCESS;
                default:
                    return ERR_ILLEGAL_PARAMS;
            }
        case DBC_WIN_PROPERTY_DECORATED:
            switch(action) {
                case DBC_WIN_PROPERTY_SET:
                    if (va_arg(args, int)) {
                        win->isDecorated = true;
                        zxdg_toplevel_decoration_v1_set_mode(win->zxdg_toplevel_decoration, ZXDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE);
                    }
                    else {
                        win->isDecorated = false;
                        zxdg_toplevel_decoration_v1_set_mode(win->zxdg_toplevel_decoration, ZXDG_TOPLEVEL_DECORATION_V1_MODE_CLIENT_SIDE);
                    }
                    return ERR_SUCCESS;
                case DBC_WIN_PROPERTY_GET:
                    *va_arg(args, bool*) = win->isDecorated;
                    return ERR_SUCCESS;
                case DBC_WIN_PROPERTY_QUERY:
                    return ERR_SUCCESS;
                default:
                    return ERR_ILLEGAL_PARAMS;
            }
        case DBC_WIN_PROPERTY_SIZE:
            switch(action) {
                case DBC_WIN_PROPERTY_SET:
                case DBC_WIN_PROPERTY_QUERY:
                    return ERR_NOT_SUPPORTED;
                case DBC_WIN_PROPERTY_GET:
                    *va_arg(args, uint32_t*) = win->base.width;
                    *va_arg(args, uint32_t*) = win->base.height;
                    return ERR_SUCCESS;
                default:
                    return ERR_ILLEGAL_PARAMS;
            }
        default:
            return ERR_NOT_SUPPORTED;
    }


    va_end(args);
}


DBCOptWindow* dbc_windowWLCreate(DBCWindowContext* nullable ctx) {
    static DBCOptWindow err = {0};
    ErrorCode code;

    if (!wlenv.dpy && (code = dbc_wlRuntimeInit()) != ERR_SUCCESS) {
        err.code = code;
        return &err;
    }

    DBCAllocator* alloc = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();
    const char* title = ctx && ctx->title ? ctx->title : "DBC Window";

    WLWindow* wlwin = dbc_alloc(alloc, sizeof(WLWindow));
    if (!wlwin) {
        err.code = ERR_ALLOC_FAIL;
        return &err;
    }

    memset(wlwin, 0, sizeof(*wlwin));

    *wlwin = (WLWindow){
        .base = {
            .allocator = alloc,
            .backend = DBC_WIN_BACKEND_WAYLAND,
            .vtable = {
                .poll = __dbc_windowWLPoll,
                .deinitializer = __dbc_windowWLDeinit,
                .property = __dbc_windowWLProperty
            },
            .width = ctx ? ctx->width : 800,
            .height = ctx ? ctx->height : 600
        }
    };

    wlwin->surf = wl_compositor_create_surface(wlenv.comp);

    if (wlenv.xdg_wm_base) {
        wlwin->xdg_surface = xdg_wm_base_get_xdg_surface(wlenv.xdg_wm_base, wlwin->surf);
        wlwin->xdg_toplevel = xdg_surface_get_toplevel(wlwin->xdg_surface);
        xdg_toplevel_set_title(wlwin->xdg_toplevel, title);
        xdg_surface_add_listener(wlwin->xdg_surface, &xdg_surface_listener, wlwin);
        xdg_toplevel_add_listener(wlwin->xdg_toplevel, &xdg_toplevel_listener, wlwin);

        if (wlenv.decoration_manager) {
            wlwin->zxdg_toplevel_decoration = zxdg_decoration_manager_v1_get_toplevel_decoration(wlenv.decoration_manager, wlwin->xdg_toplevel);
        }
    }
    else {
        wlwin->shell_surf = wl_shell_get_shell_surface(wlenv.shell, wlwin->surf);
        wl_shell_surface_set_toplevel(wlwin->shell_surf);
        wl_shell_surface_add_listener(wlwin->shell_surf, &shell_listener, wlwin);
    }

    wl_surface_commit(wlwin->surf);

    wlwin->base.valid = true;
    wlwin->base.code = ERR_SUCCESS;

    bool shouldDeco = ctx ? !ctx->noDecorations : true;

    if (shouldDeco) {
        dbc_windowDecorationsSet((DBCOptWindow*)wlwin, shouldDeco);
    }

    DBCFullscreenMode mode = ctx ? ctx->fullscreen : DBC_FULLSCREEN_NONE;

    if (mode != DBC_FULLSCREEN_NONE) {
        dbc_windowFullscreenSet((DBCOptWindow*)wlwin, mode);
    }

    return (DBCOptWindow*) wlwin;
}
#endif