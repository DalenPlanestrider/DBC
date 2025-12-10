#ifndef DBC_WINDOW_H
#define DBC_WINDOW_H

#include "dbc/core/core.h"
#include "dbc/core/allocator.h"
#include "dbc/core/stream.h"

CPPGUARD

#define DBC_MAX_EVENTS 256

struct DBCOptWindow;
typedef struct DBCOptWindow DBCOptWindow;

struct DBCWindowtable;
typedef struct DBCWindowVtable DBCWindowVtable;

struct DBCWindowData;
typedef struct DBCWindowData DBCWindowData;

struct DBCUINode;
typedef struct DBCUINode DBCUINode;

typedef enum DBCWinEvType_t {
    DBC_EVENT_NONE,
    DBC_EVENT_INVALID,
    DBC_EVENT_KEYPRESS,
    DBC_EVENT_KEYRELEASE,
    DBC_EVENT_MOUSEPRESS,
    DBC_EVENT_MOUSERELEASE,
    DBC_EVENT_MOUSEMOVE,
    DBC_EVENT_MOUSEENTER,
    DBC_EVENT_MOUSEEXIT,
    DBC_EVENT_SCROLL,
    DBC_EVENT_FOCUSGAIN,
    DBC_EVENT_FOCUSLOSE,
    DBC_EVENT_RESIZE,
    DBC_EVENT_CLOSE,
} DBCWinEvType;

typedef struct DBCWinEvKeyPress { uint32_t key; } DBCWinEvKeyPress;
typedef struct DBCWinEvKeyRelease { uint32_t key; } DBCWinEvKeyRelease;
typedef struct DBCWinEvMousePress { uint32_t button, x, y; } DBCWinEvMousePress;
typedef struct DBCWinEvMouseRelease { uint32_t button, x, y; } DBCWinEvMouseRelease;
typedef struct DBCWinEvMouseMove { uint32_t x, y; } DBCWinEvMouseMove;
typedef struct DBCWinEvWinResize { uint32_t w, h; } DBCWinEvWinResize;
typedef struct DBCWinEvScroll { uint32_t x, y, dir; } DBCWinEvScroll;

// TODO: refactor to a more dynamic button id system
#define DBC_SCROLL_UP 1
#define DBC_SCROLL_DOWN 2
#define DBC_SCROLL_LEFT 3
#define DBC_SCROLL_RIGHT 4

#define MOUSE_LEFT 1
#define MOUSE_RIGHT 2
#define MOUSE_CENTER 3
#define MOUSE_EXTRA1 4
#define MOUSE_EXTRA2 5

typedef struct DBCWinEv {
   DBCWinEvType type;
   union {
       DBCWinEvKeyPress keyPress;
       DBCWinEvKeyRelease keyRelease;
       DBCWinEvMousePress mousePress;
       DBCWinEvMouseRelease mouseRelease;
       DBCWinEvMouseMove mouseMove;
       DBCWinEvWinResize winResize;
       DBCWinEvScroll scroll;
   } event;
} DBCWinEv;


typedef enum DBCWindowBackend {
    DBC_WIN_BACKEND_DONT_CARE = 0,
    DBC_WIN_BACKEND_WAYLAND,
    DBC_WIN_BACKEND_XCB,
    DBC_WIN_BACKEND_X11,
    DBC_WIN_BACKEND_WINDOWS,
    DBC_WIN_BACKEND_LINUX_FB
} DBCWindowBackend;

typedef enum DBCFullscreenMode {
    DBC_FULLSCREEN_NONE = 0,
    DBC_FULLSCREEN_BORDERLESS,
    DBC_FULLSCREEN_FULL,
    DBC_FULLSCREEN_PIC_IN_PIC
} DBCFullscreenMode;


typedef struct DBCWindowContext {
    DBCAllocator* allocator;            // Default: Global Allocator
    const char* title;                  // Default: "DBC Window"
    uint32_t width, height;             // Default: 800 x 600
    DBCFullscreenMode fullscreen;       // Default: NONE
    bool noDecorations;                 // Default: false
    bool maximized;                     // Default: false

    // Attempt to enforce a particular backend. You'll get an ERR_BAD_ENVIRON if the backend isn't available
    DBCWindowBackend backend;
} DBCWindowContext;

#define DBC_WIN_PROPERTY_FULLSCREEN 1
#define DBC_WIN_PROPERTY_DECORATED 2
#define DBC_WIN_PROPERTY_MAXIMIZED 3
#define DBC_WIN_PROPERTY_MINIMIZED 4
#define DBC_WIN_PROPERTY_RESIZABLE 5
#define DBC_WIN_PROPERTY_SIZE 6

#define DBC_WIN_PROPERTY_SET 1
#define DBC_WIN_PROPERTY_GET 2
#define DBC_WIN_PROPERTY_QUERY 3

struct DBCWindowVtable {
    void (*deinitializer)(DBCOptWindow* self);
    ErrorCode (*poll)(DBCOptWindow* self);
    ErrorCode (*property)(DBCOptWindow* self, uint32_t property, uint32_t action, ...);

    // Set by the renderer when bound. May be null! Check before use.
    ErrorCode (*renderResize)(DBCOptWindow* self);
};


struct DBCOptWindow {
    // Opt values
    bool valid;
    ErrorCode code;

    // Window data
    DBCAllocator* allocator;
    DBCWindowBackend backend;
    DBCWindowVtable vtable;
    uint32_t width, height;

    // UI data
    DBCUINode* rootNode;

    // Rendering data
    void* scope;
    float clearColor[4];

    // Event buffer
    size_t head, tail;
    DBCWinEv events[DBC_MAX_EVENTS];
};

/** Create a window. Invalid windows do not require cleanup.
 * @param ctx An optional window context to specify window parameters. See struct spec for defaults
 * @return An optional window with .valid == true, or .valid == false and .code set to an error code
 */
DBCOptWindow* dbc_windowCreate(DBCWindowContext* nullable ctx);

/** Destroy a window
 * @param window The window to destroy
 */
void dbc_windowDeinit(DBCOptWindow* window);

/** Poll a window for events.
 * @param window The window to poll
 * @return ERR_ILLEGAL_PARAMS if window is NULL
 * @return ERR_OPT_INVALID if the window is not valid
 * @return (backend dependent) a code indicating if the poll operation worked
 */
ErrorCode dbc_windowPoll(DBCOptWindow* window);


/** Query the number of events currently queued in the dinwo
 * @param window The window to query
 * @return The number of events held
 */
size_t dbc_windowEventsQueued(DBCOptWindow* window);

/** Read up to maxEvents number of events into an array from a window
 * @param window The window to read from
 * @param events The array to write to
 * @param maxEvents The maximum number of events to read
 * @return ERR_ILLEGAL_PARAMS if window or events is NULL, or maxEvents is 0
 * @return ERR_OPT_INVALID if the window is not valid
 * @return An optional size with .valid == false and .code set, or .valid == true, and .bytes set to the NUMBER of events returned, not byte count
 */
DBCOptNumber dbc_windowReadEvents(DBCOptWindow* window, DBCWinEv* events, size_t maxEvents);

/** Read a single event from a window.
 * @param window The window to read from
 * @return An event of some type. The type is EVENT_INVALID if there are no events
 */
DBCWinEv dbc_windowReadEvent(DBCOptWindow* window);

/** Insert an event into the window's event queue
 * @param window The window to insert the event into
 * @param event The event to insert.
 * @return ERR_ILLEGAL_PARAMS if window or event are NULL
 * @return ERR_OPT_INVALID if the window is not valid
 * @return ERR_INSUFFICIENT_SPACE if the window's event queue is full
 * @return ERR_SUCCESS on success
 */
ErrorCode dbc_windowInsertEvent(DBCOptWindow* window, DBCWinEv* event);

ErrorCode dbc_windowUISetRoot(DBCOptWindow* window, DBCUINode* node);

/* For the "property" functions, there's three types of them, set, get, and query.
 * Set and get are fairly obvious, they set or attempt to retrieve the state of some
 * property of the window.
 * 
 * Query, on the other hand asks if a window supports SETTING a particular property.
 * For example, on Wayland, you can query a window's size, but you can't set it.
*/


static inline ErrorCode dbc_windowFullscreenSet(DBCOptWindow* window, DBCFullscreenMode mode) {
    PARAM_CHECK(window, return ERR_INVALID_STATE; )
    if (!window->valid) { return ERR_OPT_INVALID; }

    return window->vtable.property(window, DBC_WIN_PROPERTY_FULLSCREEN, DBC_WIN_PROPERTY_SET, mode);
}

static inline ErrorCode dbc_windowFullscreenGet(DBCOptWindow* window, DBCFullscreenMode* modeOut) {
    PARAM_CHECK(window, return ERR_INVALID_STATE; )
    if (!window->valid) { return ERR_OPT_INVALID; }

    return window->vtable.property(window, DBC_WIN_PROPERTY_FULLSCREEN, DBC_WIN_PROPERTY_GET, modeOut);
}

static inline ErrorCode dbc_windowFullscreenSupported(DBCOptWindow* window) {
    PARAM_CHECK(window, return ERR_INVALID_STATE; )
    if (!window->valid) { return ERR_OPT_INVALID; }

    return window->vtable.property(window, DBC_WIN_PROPERTY_FULLSCREEN, DBC_WIN_PROPERTY_QUERY);
}

static inline ErrorCode dbc_windowDecorationsSet(DBCOptWindow* window, bool decorated) {
    PARAM_CHECK(window, return ERR_INVALID_STATE; )
    if (!window->valid) { return ERR_OPT_INVALID; }

    return window->vtable.property(window, DBC_WIN_PROPERTY_DECORATED, DBC_WIN_PROPERTY_SET, decorated);
}

static inline ErrorCode dbc_windowDecorationsGet(DBCOptWindow* window, bool* decoratedOut) {
    PARAM_CHECK(window, return ERR_INVALID_STATE; )
    if (!window->valid) { return ERR_OPT_INVALID; }

    return window->vtable.property(window, DBC_WIN_PROPERTY_DECORATED, DBC_WIN_PROPERTY_GET, decoratedOut);
}

static inline ErrorCode dbc_windowDecorationsSupported(DBCOptWindow* window) {
    PARAM_CHECK(window, return ERR_INVALID_STATE; )
    if (!window->valid) { return ERR_OPT_INVALID; }

    return window->vtable.property(window, DBC_WIN_PROPERTY_FULLSCREEN, DBC_WIN_PROPERTY_QUERY);
}

static inline ErrorCode dbc_windowMaximizedSet(DBCOptWindow* window, bool maximized) {
    PARAM_CHECK(window, return ERR_INVALID_STATE; )
    if (!window->valid) { return ERR_OPT_INVALID; }

    return window->vtable.property(window, DBC_WIN_PROPERTY_MAXIMIZED, DBC_WIN_PROPERTY_SET, maximized);
}

static inline ErrorCode dbc_windowMaximizedGet(DBCOptWindow* window, bool* maximizedOut) {
    PARAM_CHECK(window, return ERR_INVALID_STATE; )
    if (!window->valid) { return ERR_OPT_INVALID; }

    return window->vtable.property(window, DBC_WIN_PROPERTY_MAXIMIZED, DBC_WIN_PROPERTY_GET, maximizedOut);
}

static inline ErrorCode dbc_windowMaximizedSupported(DBCOptWindow* window) {
    PARAM_CHECK(window, return ERR_INVALID_STATE; )
    if (!window->valid) { return ERR_OPT_INVALID; }

    return window->vtable.property(window, DBC_WIN_PROPERTY_MAXIMIZED, DBC_WIN_PROPERTY_QUERY);
}

static inline ErrorCode dbc_windowMinimizedSet(DBCOptWindow* window, bool minimized) {
    PARAM_CHECK(window, return ERR_INVALID_STATE; )
    if (!window->valid) { return ERR_OPT_INVALID; }

    return window->vtable.property(window, DBC_WIN_PROPERTY_MINIMIZED, DBC_WIN_PROPERTY_SET, minimized);
}

static inline ErrorCode dbc_windowMinimizedGet(DBCOptWindow* window, bool* minimizedOut) {
    PARAM_CHECK(window, return ERR_INVALID_STATE; )
    if (!window->valid) { return ERR_OPT_INVALID; }

    return window->vtable.property(window, DBC_WIN_PROPERTY_MINIMIZED, DBC_WIN_PROPERTY_GET, minimizedOut);
}

static inline ErrorCode dbc_windowMinimizedSupported(DBCOptWindow* window) {
    PARAM_CHECK(window, return ERR_INVALID_STATE; )
    if (!window->valid) { return ERR_OPT_INVALID; }

    return window->vtable.property(window, DBC_WIN_PROPERTY_MINIMIZED, DBC_WIN_PROPERTY_QUERY);
}

static inline ErrorCode dbc_windowResizableSet(DBCOptWindow* window, bool resizable) {
    PARAM_CHECK(window, return ERR_INVALID_STATE; )
    if (!window->valid) { return ERR_OPT_INVALID; }

    return window->vtable.property(window, DBC_WIN_PROPERTY_RESIZABLE, DBC_WIN_PROPERTY_SET, resizable);
}

static inline ErrorCode dbc_windowResizableGet(DBCOptWindow* window, bool* resizableOut) {
    PARAM_CHECK(window, return ERR_INVALID_STATE; )
    if (!window->valid) { return ERR_OPT_INVALID; }

    return window->vtable.property(window, DBC_WIN_PROPERTY_RESIZABLE, DBC_WIN_PROPERTY_GET, resizableOut);
}

static inline ErrorCode dbc_windowResizableSupported(DBCOptWindow* window) {
    PARAM_CHECK(window, return ERR_INVALID_STATE; )
    if (!window->valid) { return ERR_OPT_INVALID; }

    return window->vtable.property(window, DBC_WIN_PROPERTY_RESIZABLE, DBC_WIN_PROPERTY_QUERY);
}

static inline ErrorCode dbc_windowSizeSet(DBCOptWindow* window, uint32_t width, uint32_t height) {
    PARAM_CHECK(window, return ERR_INVALID_STATE; )
    if (!window->valid) { return ERR_OPT_INVALID; }

    return window->vtable.property(window, DBC_WIN_PROPERTY_SIZE, DBC_WIN_PROPERTY_SET, width, height);
}

static inline ErrorCode dbc_windowSizeGet(DBCOptWindow* window, uint32_t* widthOuth, uint32_t* heightOut) {
    PARAM_CHECK(window, return ERR_INVALID_STATE; )
    if (!window->valid) { return ERR_OPT_INVALID; }


    return window->vtable.property(window, DBC_WIN_PROPERTY_SIZE, DBC_WIN_PROPERTY_GET, widthOuth, heightOut);
}

static inline ErrorCode dbc_windowSizeSupported(DBCOptWindow* window) {
    PARAM_CHECK(window, return ERR_INVALID_STATE; )
    if (!window->valid) { return ERR_OPT_INVALID; }

    return window->vtable.property(window, DBC_WIN_PROPERTY_SIZE, DBC_WIN_PROPERTY_QUERY);
}

void dbc_errorPopup(const char* message);

#ifdef DBC_INTERNAL
extern ErrorCode __dbc_constructor_window(void);
extern ErrorCode __dbc_destructor_window(void);
#endif

CPPEND
#endif //DBC_WINDOW_H