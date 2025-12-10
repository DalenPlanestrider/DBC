#include "dbc/platform/linux/window/xcb.h"

#include "dbc/core/log.h"
#include "dbc/system/file.h"

#include "dbc/input/window.h"
#include "dbc/input/keyboard.h"
#include "dbc/input/mouse.h"
#include "dbc/input/keymapping.h"

#include <stdlib.h>

#if DBC_LIBRARY_XCB_PRESENT

static uint32_t xcbMouseButtonToDBCMouseButton(uint32_t button) {
    switch(button) {
        case 1: return DBC_MOUSE_BUTTON_LEFT;
        case 3: return DBC_MOUSE_BUTTON_RIGHT;
        case 2: return DBC_MOUSE_BUTTON_CENTER;
        case 9: return DBC_MOUSE_BUTTON_FORWARD;
        case 8: return DBC_MOUSE_BUTTON_BACKWARD;
        default: return DBC_MOUSE_BUTTON_NONE;
    }
}

static uint32_t xcbMouseDirToDBCAxis(uint32_t dir) {
    switch(dir) {
        case 4:
        case 5:
            return DBC_MOUSE_AXIS_SCROLL_VERTICAL;
        case 6:
        case 7:
            return DBC_MOUSE_AXIS_SCROLL_HORIZONTAL;
        default:
            return DBC_MOUSE_AXIS_NONE;
    }
}

static void dbc_xcbSourcePoll(DBCIOBusSource* self, DBCIOBus* bus) {
    DBCXCBWindow* window = (DBCXCBWindow*)self->user;
    DBCXCBSystem* system = (DBCXCBSystem*)window->base.parent;

    DBC_ASSERT(!xcb_connection_has_error(system->conn), "XCB connection shut down due to fatal error");

    ErrorCode code;
    xcb_generic_event_t* event = xcb_poll_for_event(system->conn);

    while(event) {
        switch (event->response_type & ~0x80) {
            case XCB_EXPOSE: break;
            case XCB_KEY_PRESS: {
                xcb_button_press_event_t* ev = (xcb_button_press_event_t*)event;

                DBCEventKeyPress kpe = {
                    .header = {
                        .family = DBC_EVENT_FAMILY_KEYBOARD,
                        .type = DBC_EVENT_KEY_PRESS
                    },
                    .scancode = ev->detail - 8,
                    .keycode = dbc_scancodeToKeycode(ev->detail - 8)
                };

                dbc_iobusInsert(bus, &kpe, sizeof(kpe));
                break;
            }
            case XCB_KEY_RELEASE: {
                xcb_button_release_event_t* ev = (xcb_button_release_event_t*)event;

                DBCEventKeyRelease kre = {
                    .header = {
                        .family = DBC_EVENT_FAMILY_KEYBOARD,
                        .type = DBC_EVENT_KEY_RELEASE
                    },
                    .scancode = ev->detail - 9,
                    .keycode = dbc_scancodeToKeycode(ev->detail - 8)
                };

                dbc_iobusInsert(bus, &kre, sizeof(kre));
                break;
            }
            case XCB_MOTION_NOTIFY: {
                xcb_motion_notify_event_t* e = (xcb_motion_notify_event_t*)event;

                DBCEventMouseMove mme = {
                    .header = {
                        .family = DBC_EVENT_FAMILY_MOUSE,
                        .type = DBC_EVENT_MOUSE_MOVE
                    },
                    .x = e->event_x,
                    .y = e->event_y
                };

                dbc_iobusInsert(bus, &mme, sizeof(mme));
                break;
            }
            case XCB_BUTTON_PRESS: {
                xcb_button_press_event_t* ev = (xcb_button_press_event_t*)event;

                if (ev->detail >= 4 && ev->detail <= 7) {
                    DBCEventMouseScroll mse = {
                        .header = {
                            .family = DBC_EVENT_FAMILY_MOUSE,
                            .type = DBC_EVENT_MOUSE_SCROLL
                        },
                        .axis = {
                            .raw = ev->detail,
                            .logical = xcbMouseDirToDBCAxis(ev->detail),
                            .value = (ev->detail == 5 || ev->detail == 6) ? -1.0f : 1.0f,
                        },
                        .x = ev->event_x,
                        .y = ev->event_y
                    };

                    dbc_iobusInsert(bus, &mse, sizeof(mse));
                }
                else {
                    DBCEventMouseButtonPress bpe = {
                        .header = {
                            .family = DBC_EVENT_FAMILY_MOUSE,
                            .type = DBC_EVENT_MOUSE_BUTTON_PRESS,
                        },
                        .button = {
                            .raw = ev->detail,
                            .logical = xcbMouseButtonToDBCMouseButton(ev->detail)
                        },
                        .x = ev->event_x,
                        .y = ev->event_y,
                    };

                    dbc_iobusInsert(bus, &bpe, sizeof(bpe));
                }

                break;
            }
            case XCB_BUTTON_RELEASE: {
                xcb_button_release_event_t* ev = (xcb_button_release_event_t*)event;

                if (ev->detail < 4 || ev->detail > 7) {
                    DBCEventMouseButtonRelease bre = {
                        .header = {
                            .family = DBC_EVENT_FAMILY_MOUSE,
                            .type = DBC_EVENT_MOUSE_BUTTON_RELEASE,
                        },
                        .button = {
                            .raw = ev->detail,
                            .logical = xcbMouseButtonToDBCMouseButton(ev->detail)
                        },
                        .x = ev->event_x,
                        .y = ev->event_y,
                    };

                    dbc_iobusInsert(bus, &bre, sizeof(bre));
                }

                break;
            }
            case XCB_CONFIGURE_NOTIFY: {
                xcb_configure_notify_event_t* ev = (xcb_configure_notify_event_t*)event;

                if (ev->width != window->base.width || ev->height != window->base.height) {
                    window->base.width = ev->width;
                    window->base.height = ev->height;

                    if (window->base.vtable.renderResize) {
                        if ((code = window->base.vtable.renderResize((DBCWindow*)window)) != ERR_SUCCESS) {
                            DBC_WARN("XCB: failed to call renderer resize: {code}", code);
                        }
                    }

                    DBCEventWinResize wre = {
                        .header = {
                            .family = DBC_EVENT_FAMILY_WINDOW,
                            .type = DBC_EVENT_WINDOW_RESIZE
                        },
                        .height = ev->height,
                        .width = ev->width,
                        .window = (DBCWindow*)window
                    };

                    dbc_iobusInsert(bus, &wre, sizeof(wre));
                }

                break;
            }
            case XCB_CLIENT_MESSAGE: {
                xcb_client_message_event_t* ev = (xcb_client_message_event_t*)event;

                if (ev->data.data32[0] == system->atoms.WM_DELETE_WINDOW) {
                    DBCEventWinClose wce = {
                        .header = {
                            .family = DBC_EVENT_FAMILY_WINDOW,
                            .type = DBC_EVENT_WINDOW_CLOSE
                        },
                        .window = (DBCWindow*)window
                    };

                    dbc_iobusInsert(bus, &wce, sizeof(wce));
                }

                break;
            }
        }

    nextevent:
        free(event);
        event = xcb_poll_for_event(system->conn);
    }
}

static ErrorCode dbc_xcbWindowProperty(DBCWindow* w, uint32_t property, uint32_t action, ...) {
    DBCXCBWindow* window = (DBCXCBWindow*)w;
    DBCXCBSystem* system = (DBCXCBSystem*)window->base.parent;

    ErrorCode code;

    va_list args;
    va_start(args, action);

    switch(property) {
        case DBC_WIN_PROPERTY_FULLSCREEN:
        switch(action) {
            case DBC_WIN_PROPERTY_GET:
                *va_arg(args, DBCFullscreenMode*) = window->fullscreenMode;
                code = ERR_SUCCESS;
                goto end;
            case DBC_WIN_PROPERTY_SET:
            {
                DBCFullscreenMode mode = va_arg(args, DBCFullscreenMode);
                if (mode == DBC_FULLSCREEN_BORDERLESS) { mode = DBC_FULLSCREEN_FULL; }

                if (mode != DBC_FULLSCREEN_NONE && mode != DBC_FULLSCREEN_FULL) {
                    code = ERR_ILLEGAL_PARAMS;
                    goto end;
                }

                if (mode == window->fullscreenMode) {
                    code = ERR_SUCCESS;
                    goto end;
                }

                xcb_client_message_event_t ev = {
                    .response_type = XCB_CLIENT_MESSAGE,
                    .format = 32,
                    .window = window->window,
                    .type = system->atoms._NET_WM_STATE,
                    .data.data32 = {
                        mode == DBC_FULLSCREEN_NONE ? 0 : 1,  // 0 = remove, 1 = add
                        system->atoms._NET_WM_STATE_FULLSCREEN,
                        0,
                        1,  // source indication: 1 = application
                        0
                    }
                };

                xcb_send_event(system->conn, 0, system->root, XCB_EVENT_MASK_STRUCTURE_NOTIFY | XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT, (char*)&ev);
                xcb_flush(system->conn);

                window->fullscreenMode = mode;
                code = ERR_SUCCESS;
                goto end;
            }
            case DBC_WIN_PROPERTY_QUERY:
                code = ERR_SUCCESS;
                goto end;
        }
        case DBC_WIN_PROPERTY_DECORATED:
        switch(property) {
            case DBC_WIN_PROPERTY_GET:
            case DBC_WIN_PROPERTY_SET:
            case DBC_WIN_PROPERTY_QUERY:
                code = ERR_SUCCESS;
                goto end;
        }
        case DBC_WIN_PROPERTY_MAXIMIZED:
        switch(property) {
            case DBC_WIN_PROPERTY_GET:
            case DBC_WIN_PROPERTY_SET:
            case DBC_WIN_PROPERTY_QUERY:
                code = ERR_SUCCESS;
                goto end;
        }
        case DBC_WIN_PROPERTY_MINIMIZED:
        switch(property) {
            case DBC_WIN_PROPERTY_GET:
            case DBC_WIN_PROPERTY_SET:
            case DBC_WIN_PROPERTY_QUERY:
                code = ERR_SUCCESS;
                goto end;
        }
        case DBC_WIN_PROPERTY_RESIZABLE:
        switch(property) {
            case DBC_WIN_PROPERTY_GET:
            case DBC_WIN_PROPERTY_SET:
            case DBC_WIN_PROPERTY_QUERY:
                code = ERR_SUCCESS;
                goto end;
        }
        case DBC_WIN_PROPERTY_SIZE:
        switch(property) {
            case DBC_WIN_PROPERTY_GET:
            case DBC_WIN_PROPERTY_SET:
            case DBC_WIN_PROPERTY_QUERY:
                code = ERR_SUCCESS;
                goto end;
        }

        default:
            return ERR_ILLEGAL_PARAMS;
    }

end:
    va_end(args);

    xcb_flush(system->conn);
    return code;
}













static ErrorCode dbc_xcbSystemInit(DBCWindowSystem* s, DBCWindowSystemContext* ctx) {
    DBCXCBSystem* self = (DBCXCBSystem*)s;

    ErrorCode code;

    self->maxEvents = ctx->maxEvents;

    self->conn = xcb_connect(NULL, NULL);
    if (!self->conn || xcb_connection_has_error(self->conn)) {
        code = ERR_SYSCALL_FAIL;
        goto error;
    }

    xcb_intern_atom_cookie_t deleteCookie = xcb_intern_atom(self->conn, 0, dbc_strlenC("WM_DELETE_WINDOW"), "WM_DELETE_WINDOW");
    xcb_intern_atom_reply_t* deleteReply = xcb_intern_atom_reply(self->conn, deleteCookie, NULL);
    self->atoms.WM_DELETE_WINDOW = deleteReply->atom;

    DBC_ASSERT(!xcb_connection_has_error(self->conn), "XCB connection shut down due to fatal error");

    xcb_intern_atom_cookie_t protoCookie = xcb_intern_atom(self->conn, 0, dbc_strlenC("WM_PROTOCOLS"), "WM_PROTOCOLS");
    xcb_intern_atom_reply_t* protoReply = xcb_intern_atom_reply(self->conn, protoCookie, NULL);
    self->atoms.WM_PROTOCOLS = protoReply->atom;

    DBC_ASSERT(!xcb_connection_has_error(self->conn), "XCB connection shut down due to fatal error");

    xcb_intern_atom_cookie_t wmCookie = xcb_intern_atom(self->conn, 0, dbc_strlenC("_NET_WM_STATE"), "_NET_WM_STATE");
    xcb_intern_atom_reply_t* wmReply  = xcb_intern_atom_reply(self->conn, wmCookie, NULL);
    self->atoms._NET_WM_STATE = wmReply->atom;

    DBC_ASSERT(!xcb_connection_has_error(self->conn), "XCB connection shut down due to fatal error");

    xcb_intern_atom_cookie_t wmFullCookie = xcb_intern_atom(self->conn, 0, dbc_strlenC("_NET_WM_STATE_FULLSCREEN"), "_NET_WM_STATE_FULLSCREEN");
    xcb_intern_atom_reply_t* wmFullReply = xcb_intern_atom_reply(self->conn, wmFullCookie, NULL);
    self->atoms._NET_WM_STATE_FULLSCREEN = wmFullReply->atom;

    DBC_ASSERT(!xcb_connection_has_error(self->conn), "XCB connection shut down due to fatal error");

    free(deleteReply);
    free(protoReply);
    free(wmReply);
    free(wmFullReply);



    xcb_setup_t* setup = xcb_get_setup(self->conn);
    xcb_screen_iterator_t iter = xcb_setup_roots_iterator(setup);
    xcb_screen_t* screen = iter.data;

    self->screen = screen;
    self->root = screen->root;



    self->windowCount = ctx->maxWindows;
    self->windows = dbc_alloc(self->base.allocator, self->windowCount * sizeof(DBCXCBWindow));
    if (!self->windows) {
        code = ERR_ALLOC_FAIL;
        goto error;
    }

    memset(self->windows, 0, self->windowCount * sizeof(*self->windows));



    return ERR_SUCCESS;

error:
    if (self->windows) {
        dbc_free(self->base.allocator, self->windows);
        self->windows = NULL;
        self->windowCount = 0;
    }

    if (self->conn) {
        xcb_disconnect(self->conn);
        self->conn = NULL;
    }

    return code;
}

static void dbc_xcbSystemDeinit(DBCWindowSystem* s) {
    DBCXCBSystem* self = (DBCXCBSystem*)s;

    for(size_t i = 0; i < self->windowCount; i++) {
        if (self->windows[i].active) {
            self->base.vtable.windowDestroy(s, (DBCWindow*)&self->windows[i]);
        }
    }

    dbc_free(self->base.allocator, self->windows);
    self->windows = NULL;
    self->windowCount = 0;


    #if DBC_LIBRARY_XCB_EWMH_PRESENT
    xcb_ewmh_connection_wipe(&self->ewmhconn);
    #endif

    xcb_disconnect(self->conn);
}

static DBCOptWindow dbc_xcbSystemWindowCreate(DBCWindowSystem* s, DBCWindowContext* ctx) {
    DBCXCBSystem* self = (DBCXCBSystem*)s;

    DBCXCBWindow* win = NULL;

    for(size_t i = 0; i < self->windowCount; i++) {
        if (!self->windows[i].active) {
            win = &self->windows[i];
            break;
        }
    }

    if (!win) {
        return (DBCOptWindow){ .code = ERR_INSUFFICIENT_SPACE };
    }

    memset(win, 0, sizeof(*win));

    win->base.parent = s;

    win->base.bus = dbc_iobusInit(self->base.allocator);
    if (!win->base.bus) { return (DBCOptWindow){ .code = ERR_ALLOC_FAIL }; }



    uint32_t winid = xcb_generate_id(self->conn);
    win->window = winid;


    uint32_t valueMask, valueList[32];
    valueMask = XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK;
    valueList[0] = self->screen->black_pixel;
    valueList[1] =
        XCB_EVENT_MASK_KEY_PRESS |
        XCB_EVENT_MASK_KEY_RELEASE |
        XCB_EVENT_MASK_BUTTON_PRESS |
        XCB_EVENT_MASK_BUTTON_RELEASE |
        XCB_EVENT_MASK_POINTER_MOTION |
        XCB_EVENT_MASK_STRUCTURE_NOTIFY |
        XCB_EVENT_MASK_EXPOSURE;

    uint16_t width = ctx ? (uint16_t)ctx->width : 800;
    uint16_t height = ctx ? (uint16_t)ctx->height : 600;
    const char* title = ctx && ctx->title ? ctx->title : "DBC Window";

    xcb_create_window(self->conn, XCB_COPY_FROM_PARENT, winid, self->root, 0, 0, width, height, 10, XCB_WINDOW_CLASS_INPUT_OUTPUT, self->screen->root_visual, valueMask, valueList);

    #if DBC_LIBRARY_XCB_EWMH_PRESENT
    xcb_intern_atom_cookie_t* ewmh_cookie = xcb_ewmh_init_atoms(self->conn, &self->ewmhconn);
    if (!xcb_ewmh_init_atoms_replies(&self->ewmhconn, ewmh_cookie, NULL)) {
        DBC_ERROR("WB_XCB ewmh cookie error?");
    }
    else {
        xcb_ewmh_set_wm_name(&self->ewmhconn, winid, strlen(title), title);
    }
    #endif

    xcb_change_property(self->conn, XCB_PROP_MODE_REPLACE, win->window, self->atoms.WM_PROTOCOLS, XCB_ATOM_ATOM, 32, 1, &self->atoms.WM_DELETE_WINDOW);

    xcb_map_window(self->conn, winid);

    xcb_flush(self->conn);

    win->base.height = height;
    win->base.width = width;

    win->base.vtable = (DBCWindowVtable){
        .property = dbc_xcbWindowProperty
    };

    DBCIOBusSource src = {
        .user = win,
        .poll = dbc_xcbSourcePoll,
        .filter = DBC_EVENT_FAMILY_ALL
    };

    ErrorCode code;
    try(dbc_iobusAddSource(win->base.bus, &src)) {
        s->vtable.windowDestroy(s, (DBCWindow*)win);
        return (DBCOptWindow){ .code = code };
    }

    return (DBCOptWindow){
        .valid = true,
        .window = (DBCWindow*)win
    };
}

static void dbc_xcbSystemWindowDestroy(DBCWindowSystem* s, DBCWindow* window) {
    DBCXCBSystem* self = (DBCXCBSystem*)s;

    for(size_t i = 0; i < self->windowCount; i++) {
        if (window == (DBCWindow*)&self->windows[i]) {
            self->windows[i].active = false;

            xcb_void_cookie_t cookie = xcb_destroy_window_checked(self->conn, self->windows[i].window);

            xcb_generic_error_t* error = xcb_request_check(self->conn, cookie);
            if (error) {
                DBC_WARN("Failed to destroy window");
                free(error);
                return;
            }

            xcb_flush(self->conn);


            dbc_iobusDeinit(window->bus);
            return;
        }
    }
}

#endif


ErrorCode dbc_xcbSupported() {
    return dbc_libIsAvailableXCB() == ERR_SUCCESS && dbc_libIsAvailableXCB_EWMH() == ERR_SUCCESS;
}

DBCWindowSystem* dbc_xcbSystemCreate(DBCAllocator* allocator, DBCWindowSystemContext* ctx) {
    #if DBC_LIBRARY_XCB_PRESENT
    ErrorCode code;
    if (!dbc_libIsLoadedXCB()) {
        if ((code = dbc_libLoadXCB())) { return NULL; }
    }

    if (!dbc_libIsLoadedXCB_EWMH()) {
        if ((code = dbc_libLoadXCB_EWMH())) { return NULL; }
    }

    DBCXCBSystem* system = dbc_alloc(allocator, sizeof(DBCXCBSystem));
    if (!system) { return NULL; }

    system->base.allocator = allocator;
    system->base.api = DBC_WINDOWAPI_XCB;
    system->base.vtable = (DBCWindowSystemVtable){
        .init = dbc_xcbSystemInit,
        .deinit = dbc_xcbSystemDeinit,
        .windowCreate = dbc_xcbSystemWindowCreate,
        .windowDestroy = dbc_xcbSystemWindowDestroy
    };

    return (DBCWindowSystem*)system;

    #else
    return NULL;
    #endif
}