#include "dbc/window/window.h"
#include "dbc/core/log.h"
#include "dbc/system/file.h"
#include "dbc/system/os.h"



/*
#include "dbc/render/render.h"

#if DBC_LIBRARY_WAYLAND_PRESENT
#include "dbc/platform/linux/window/wayland.h"
#endif

#if DBC_LIBRARY_XCB_PRESENT
#include "dbc/platform/linux/window/xcb.h"
#endif

#if DBC_LIBRARY_XLIB_PRESENT
//#include "x11.c"
#endif

CPPGUARD

ErrorCode __dbc_constructor_window(void) {
    return ERR_SUCCESS;
}

ErrorCode __dbc_destructor_window(void) {
    #if DBC_ENABLE_XCB
    dbc_libraryClose(xcb.xcb);
    dbc_libraryClose(xcb.ewmh);
    #endif

    #if DBC_ENABLE_X11
    dbc_libraryClose(x11.lib);
    #endif

    #if DBC_ENABLE_WAYLAND
    #endif

    return ERR_SUCCESS;
}



static DBCOptWindow* (* const winfuncs[])(DBCWindowContext* nullable ctx) = {
    #if DBC_LIBRARY_WAYLAND_PRESENT
    dbc_windowWLCreate,
    #endif

    #if DBC_LIBRARY_XCB_PRESENT
    dbc_windowXCBCreate,
    #endif

    #if DBC_LIBRARY_XLIB_PRESENT
    //dbc_windowX11Create,
    #endif
};

static const DBCWindowBackend backends[] = {
    #if DBC_LIBRARY_WAYLAND_PRESENT
    DBC_WIN_BACKEND_WAYLAND,
    #endif
    
    #if DBC_LIBRARY_XCB_PRESENT
    DBC_WIN_BACKEND_XCB,
    #endif
    
    #if DBC_LIBRARY_XLIB_PRESENT
    DBC_WIN_BACKEND_X11
    #endif
};


DBCOptWindow* dbc_windowCreate(DBCWindowContext* nullable ctx) {
    static DBCOptWindow err = {0};

    if (ctx && ctx->width == 0) { ctx->width = 800; }
    if (ctx && ctx->height == 0) { ctx->height = 600; }

    const size_t backendCount = sizeof(backends) / sizeof(backends[0]);
    const size_t funcCount = sizeof(winfuncs) / sizeof(winfuncs[0]);

    DBCOptWindow* retwin = NULL;

    DBCWindowBackend backend = ctx && ctx->backend ? ctx->backend : DBC_WIN_BACKEND_DONT_CARE;

    #if DBC_OS_LINUX
    if (dbc_getEnv("RENDERDOC_CAPOPTS")) {
        DBC_INFO("Detected running under Linux/Renderdoc, enforcing XCB backend");
        backend = DBC_WIN_BACKEND_XCB;
    }
    #endif

    if (backend != DBC_WIN_BACKEND_DONT_CARE) {
        for(size_t i = 0; i < backendCount; i++) {
            if (backend == backends[i]) {
                return winfuncs[i](ctx);
            }
        }

        DBC_ERROR("No such backend for window");
        err.code = ERR_BAD_ENVIRON;
        return &err;
    }
    else {
        for(size_t i = 0; i < funcCount; i++) {
            DBCOptWindow* win = winfuncs[i](ctx);

            if (win->valid) {
                retwin = win;
                break;
            }
        }
    }

    if (retwin) { return retwin; }

    err.code = ERR_BAD_ENVIRON;
    return &err;
}

void dbc_windowDeinit(DBCOptWindow* window) {
    if (!window || !window->valid) { return; }

    if (window->scope)  {
        dbc_renderUnbind(window);
    }

    window->vtable.deinitializer(window);

    if (window->allocator) {
        dbc_free(window->allocator, window);
    }
}

ErrorCode dbc_windowPoll(DBCOptWindow* window) {
    return window->vtable.poll(window);
}

size_t dbc_windowEventsQueued(DBCOptWindow* window) {
    if (!window) { return 0; }

    if (window->tail < window->head) {
        return window->tail + DBC_MAX_EVENTS - window->head;
    }
    else {
        return window->tail - window->head;
    }
}

DBCOptNumber dbc_windowReadEvents(DBCOptWindow* window, DBCWinEv* events, size_t maxEvents) {
    PARAM_CHECK(window && events && maxEvents > 0,
        return (DBCOptNumber){ .code = ERR_ILLEGAL_PARAMS };
    )

    if (!window->valid) { return (DBCOptNumber){ .code = ERR_OPT_INVALID }; }

    size_t read = 0;

    for(size_t i = 0; i < maxEvents; i++) {
        if (window->head == window->tail) { break; }

        size_t nextHead = (window->head + 1) % DBC_MAX_EVENTS;
        events[i] = window->events[window->head];
        window->head = nextHead;
    }

    return (DBCOptNumber){
        .valid = true,
        .code = ERR_SUCCESS,
        .type = DBC_NUMBER_SIZE,
        .val.size = read
    };
}

DBCWinEv dbc_windowReadEvent(DBCOptWindow* window) {
    PARAM_CHECK(window,
        return (DBCWinEv){ .type = DBC_EVENT_INVALID };
    )

    if (!window->valid || window->head == window->tail) { return (DBCWinEv){ .type = DBC_EVENT_INVALID }; }

    size_t nextHead = (window->head + 1) % DBC_MAX_EVENTS;
    DBCWinEv ev = window->events[window->head];
    window->head = nextHead;
    return ev;
}

ErrorCode dbc_windowInsertEvent(DBCOptWindow* window, DBCWinEv* event) {
    PARAM_CHECK(window && event,
        return ERR_ILLEGAL_PARAMS;
    )

    if (!window->valid) { return ERR_OPT_INVALID; }

    size_t nextTail = (window->tail + 1) % DBC_MAX_EVENTS;
    if (nextTail == window->head) { return ERR_INSUFFICIENT_SPACE; }

    window->events[window->tail] = *event;
    window->tail = nextTail;

    return ERR_SUCCESS;
}




void dbc_errorPopup(const char* message) {
const char* script = 
"import sys\n"
"\n"
"def try_qt6(message):\n"
"    try:\n"
"        from PyQt6.QtWidgets import QApplication, QMessageBox\n"
"        app = QApplication(sys.argv)\n"
"        QMessageBox.information(None, \"Popup\", message)\n"
"        return True\n"
"    except ImportError:\n"
"        return False\n"
"\n"
"def try_qt5(message):\n"
"    try:\n"
"        from PyQt5.QtWidgets import QApplication, QMessageBox\n"
"        app = QApplication(sys.argv)\n"
"        QMessageBox.information(None, \"Popup\", message)\n"
"        return True\n"
"    except ImportError:\n"
"        return False\n"
"\n"
"def try_gtk(message):\n"
"    try:\n"
"        import gi\n"
"        gi.require_version('Gtk', '3.0')\n"
"        from gi.repository import Gtk\n"
"        dialog = Gtk.MessageDialog(\n"
"            parent=None,\n"
"            flags=0,\n"
"            message_type=Gtk.MessageType.INFO,\n"
"            buttons=Gtk.ButtonsType.OK,\n"
"            text=message\n"
"        )\n"
"        dialog.run()\n"
"        dialog.destroy()\n"
"        return True\n"
"    except ImportError:\n"
"        return False\n"
"\n"
"def main():\n"
"    if len(sys.argv) != 2:\n"
"        print(\"Usage: python script.py <message>\")\n"
"        sys.exit(1)\n"
"\n"
"    message = sys.argv[1]\n"
"\n"
"    if try_qt6(message):\n"
"        print(\"Used Qt6\")\n"
"    elif try_qt5(message):\n"
"        print(\"Used Qt5\")\n"
"    elif try_gtk(message):\n"
"        print(\"Used GTK\")\n"
"    else:\n"
"        print(\"Failed to display popup. Make sure Qt6, Qt5, or GTK is installed.\")\n"
"\n"
"if __name__ == \"__main__\":\n"
"    main()";

    DBC_FATAL(message);

    const char* argv[4] = { "-c", script, message, NULL };

    DBCOptProc proc = dbc_processSpawn("python", argv, NULL);
    if (!proc.valid) {
        proc = dbc_processSpawn("python3", argv, NULL);
        if (!proc.valid) {
            proc = dbc_processSpawn("python2", argv, NULL);
        }
    }

}
*/