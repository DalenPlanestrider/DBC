#ifndef DBC_WINDOWBASE_H
#define DBC_WINDOWBASE_H

#include "dbc/core/allocator.h"
#include "dbc/core/optionals.h"
#include "dbc/window/windowapis.h"
#include "dbc/input/bus.h"

#define DBC_WIN_PROPERTY_FULLSCREEN 1
#define DBC_WIN_PROPERTY_DECORATED 2
#define DBC_WIN_PROPERTY_MAXIMIZED 3
#define DBC_WIN_PROPERTY_MINIMIZED 4
#define DBC_WIN_PROPERTY_RESIZABLE 5
#define DBC_WIN_PROPERTY_SIZE 6

#define DBC_WIN_PROPERTY_SET 1
#define DBC_WIN_PROPERTY_GET 2
#define DBC_WIN_PROPERTY_QUERY 3

typedef enum DBCFullscreenMode {
    DBC_FULLSCREEN_NONE = 0,
    DBC_FULLSCREEN_BORDERLESS,
    DBC_FULLSCREEN_FULL,
    DBC_FULLSCREEN_PIC_IN_PIC
} DBCFullscreenMode;

struct DBCWindowSystem;
typedef struct DBCWindowSystem DBCWindowSystem;

struct DBCWindow;
typedef struct DBCWindow DBCWindow;

struct DBCWindowVtable;
typedef struct DBCWindowVtable DBCWindowVtable;

struct DBCWindowContext;
typedef struct DBCWindowContext DBCWindowContext;

struct DBCWindowVtable {
    ErrorCode (*property)(DBCWindow* self, uint32_t property, uint32_t action, ...);

    // Set by the renderer when bound. May be null! Check before use.
    ErrorCode (*renderResize)(DBCWindow* self);
};

struct DBCWindow {
    DBCWindowSystem* parent;
    DBCWindowVtable vtable;
    uint32_t windowID;
    uint32_t width, height;

    void* renderData;

    DBCIOBus* bus;
};

typedef struct {
    bool valid;
    ErrorCode code;
    DBCWindow* window;
} DBCOptWindow;

struct DBCWindowContext {
    const char* title;                  // Default: "DBC Window"
    uint32_t width, height;             // Default: 800 x 600
    DBCFullscreenMode fullscreen;       // Default: NONE
    bool noDecorations;                 // Default: false
    bool maximized;                     // Default: false
};

DBCOptWindow dbc_windowCreate(DBCWindowSystem* sys, DBCWindowContext* nullable ctx);
void dbc_windowDestroy(DBCWindow* window);

/** Poll a window for events.
 * @param window The window to poll
 */
void dbc_windowPoll(DBCWindow* window);


/** Query the number of events currently queued in the window
 * @param window The window to query
 * @return The number of events held
 */
size_t dbc_windowEventsQueued(DBCWindow* window);


DBCEventHeader* dbc_windowEventsPeek(DBCWindow* window);
void dbc_windowEventsConsume(DBCWindow* window);

static inline ErrorCode dbc_windowFullscreenSet(DBCWindow* window, DBCFullscreenMode mode) {
    PARAM_CHECK(window, return ERR_ILLEGAL_PARAMS; )
    return window->vtable.property(window, DBC_WIN_PROPERTY_FULLSCREEN, DBC_WIN_PROPERTY_SET, mode);
}

static inline ErrorCode dbc_windowFullscreenGet(DBCWindow* window, DBCFullscreenMode* modeOut) {
    PARAM_CHECK(window, return ERR_ILLEGAL_PARAMS; )
    return window->vtable.property(window, DBC_WIN_PROPERTY_FULLSCREEN, DBC_WIN_PROPERTY_GET, modeOut);
}

static inline ErrorCode dbc_windowFullscreenSupported(DBCWindow* window) {
    PARAM_CHECK(window, return ERR_ILLEGAL_PARAMS; )
    return window->vtable.property(window, DBC_WIN_PROPERTY_FULLSCREEN, DBC_WIN_PROPERTY_QUERY);
}

static inline ErrorCode dbc_windowDecorationsSet(DBCWindow* window, bool decorated) {
    PARAM_CHECK(window, return ERR_ILLEGAL_PARAMS; )
    return window->vtable.property(window, DBC_WIN_PROPERTY_DECORATED, DBC_WIN_PROPERTY_SET, decorated);
}

static inline ErrorCode dbc_windowDecorationsGet(DBCWindow* window, bool* decoratedOut) {
    PARAM_CHECK(window, return ERR_ILLEGAL_PARAMS; )
    return window->vtable.property(window, DBC_WIN_PROPERTY_DECORATED, DBC_WIN_PROPERTY_GET, decoratedOut);
}

static inline ErrorCode dbc_windowDecorationsSupported(DBCWindow* window) {
    PARAM_CHECK(window, return ERR_ILLEGAL_PARAMS; )
    return window->vtable.property(window, DBC_WIN_PROPERTY_FULLSCREEN, DBC_WIN_PROPERTY_QUERY);
}

static inline ErrorCode dbc_windowMaximizedSet(DBCWindow* window, bool maximized) {
    PARAM_CHECK(window, return ERR_ILLEGAL_PARAMS; )
    return window->vtable.property(window, DBC_WIN_PROPERTY_MAXIMIZED, DBC_WIN_PROPERTY_SET, maximized);
}

static inline ErrorCode dbc_windowMaximizedGet(DBCWindow* window, bool* maximizedOut) {
    PARAM_CHECK(window, return ERR_ILLEGAL_PARAMS; )
    return window->vtable.property(window, DBC_WIN_PROPERTY_MAXIMIZED, DBC_WIN_PROPERTY_GET, maximizedOut);
}

static inline ErrorCode dbc_windowMaximizedSupported(DBCWindow* window) {
    PARAM_CHECK(window, return ERR_ILLEGAL_PARAMS; )
    return window->vtable.property(window, DBC_WIN_PROPERTY_MAXIMIZED, DBC_WIN_PROPERTY_QUERY);
}

static inline ErrorCode dbc_windowMinimizedSet(DBCWindow* window, bool minimized) {
    PARAM_CHECK(window, return ERR_ILLEGAL_PARAMS; )
    return window->vtable.property(window, DBC_WIN_PROPERTY_MINIMIZED, DBC_WIN_PROPERTY_SET, minimized);
}

static inline ErrorCode dbc_windowMinimizedGet(DBCWindow* window, bool* minimizedOut) {
    PARAM_CHECK(window, return ERR_ILLEGAL_PARAMS; )
    return window->vtable.property(window, DBC_WIN_PROPERTY_MINIMIZED, DBC_WIN_PROPERTY_GET, minimizedOut);
}

static inline ErrorCode dbc_windowMinimizedSupported(DBCWindow* window) {
    PARAM_CHECK(window, return ERR_ILLEGAL_PARAMS; )
    return window->vtable.property(window, DBC_WIN_PROPERTY_MINIMIZED, DBC_WIN_PROPERTY_QUERY);
}

static inline ErrorCode dbc_windowResizableSet(DBCWindow* window, bool resizable) {
    PARAM_CHECK(window, return ERR_ILLEGAL_PARAMS; )
    return window->vtable.property(window, DBC_WIN_PROPERTY_RESIZABLE, DBC_WIN_PROPERTY_SET, resizable);
}

static inline ErrorCode dbc_windowResizableGet(DBCWindow* window, bool* resizableOut) {
    PARAM_CHECK(window, return ERR_ILLEGAL_PARAMS; )
    return window->vtable.property(window, DBC_WIN_PROPERTY_RESIZABLE, DBC_WIN_PROPERTY_GET, resizableOut);
}

static inline ErrorCode dbc_windowResizableSupported(DBCWindow* window) {
    PARAM_CHECK(window, return ERR_ILLEGAL_PARAMS; )
    return window->vtable.property(window, DBC_WIN_PROPERTY_RESIZABLE, DBC_WIN_PROPERTY_QUERY);
}

static inline ErrorCode dbc_windowSizeSet(DBCWindow* window, uint32_t width, uint32_t height) {
    PARAM_CHECK(window, return ERR_ILLEGAL_PARAMS; )
    return window->vtable.property(window, DBC_WIN_PROPERTY_SIZE, DBC_WIN_PROPERTY_SET, width, height);
}

static inline ErrorCode dbc_windowSizeGet(DBCWindow* window, uint32_t* widthOuth, uint32_t* heightOut) {
    PARAM_CHECK(window, return ERR_ILLEGAL_PARAMS; )
    return window->vtable.property(window, DBC_WIN_PROPERTY_SIZE, DBC_WIN_PROPERTY_GET, widthOuth, heightOut);
}

static inline ErrorCode dbc_windowSizeSupported(DBCWindow* window) {
    PARAM_CHECK(window, return ERR_ILLEGAL_PARAMS; )
    return window->vtable.property(window, DBC_WIN_PROPERTY_SIZE, DBC_WIN_PROPERTY_QUERY);
}

#endif //DBC_WINDOWBASE_H
