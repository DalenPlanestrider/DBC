#ifndef DBC_XCB_H
#define DBC_XCB_H

#include "dbc/window/windowbase.h"
#include "dbc/window/windowsystem.h"


struct DBCXCBWindow;
typedef struct DBCXCBWindow DBCXCBWindow;

struct DBCXCBSystem;
typedef struct DBCXCBSystem DBCXCBSystem;

#if DBC_LIBRARY_XCB_PRESENT
#include "dbc/platform/linux/lib/xcb.h"
#include "dbc/platform/linux/lib/xcb_ewmh.h"

struct DBCXCBWindow {
    DBCWindow base;
    bool active;
    xcb_window_t window;
    DBCFullscreenMode fullscreenMode;
};

struct DBCXCBSystem {
    DBCWindowSystem base;
    xcb_connection_t* conn;

    #if DBC_LIBRARY_XCB_EWMH_PRESENT
    xcb_ewmh_connection_t ewmhconn;
    #endif

    struct {
        xcb_atom_t WM_DELETE_WINDOW, WM_PROTOCOLS, _NET_WM_STATE, _NET_WM_STATE_FULLSCREEN;
    } atoms;

    xcb_screen_t* screen; // Recall that in X11, most setups have one screen, even if they're multiple monitor setups
    xcb_window_t root;

    size_t maxEvents;
    DBCXCBWindow* windows;
    size_t windowCount;
};
#endif

ErrorCode dbc_xcbSupported();
DBCWindowSystem* dbc_xcbSystemCreate(DBCAllocator* allocator, DBCWindowSystemContext* ctx);



#endif //DBC_XCB_H
/*
#ifndef DBC_XCB_H
#define DBC_XCB_H

#include "dbc/platform/linux/lib/xcb.h"
#include "dbc/platform/linux/lib/xcb_ewmh.h"
#include "dbc/window/window.h"

struct XCBEnv {
    xcb_connection_t* conn;
    xcb_ewmh_connection_t ewmhconn;
};

struct XCBAtoms {
    xcb_atom_t WM_DELETE_WINDOW;
    xcb_atom_t WM_PROTOCOLS;
};

typedef struct XCBWin {
    DBCOptWindow base;
    xcb_window_t window;
} XCBWin;

extern struct XCBEnv xcbenv;
extern struct XCBAtoms atoms;

DBCOptWindow* dbc_windowXCBCreate(DBCWindowContext* nullable ctx);

#endif //DBC_XCB_H
*/