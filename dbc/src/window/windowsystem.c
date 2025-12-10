#include "dbc/window/windowsystem.h"
#include "dbc/core/log.h"

#if DBC_LIBRARY_WAYLAND_PRESENT
#include "dbc/platform/linux/window/wayland.h"
#endif

#if DBC_LIBRARY_XCB_PRESENT
#include "dbc/platform/linux/window/xcb.h"
#endif

#if DBC_OS_WINDOWS
#include "dbc/platform/windows/window/window.h"
#endif

typedef ErrorCode (*SupportFunc)();
typedef DBCWindowSystem* (*CreateFunc)(DBCAllocator* alloc, DBCWindowSystemContext* ctx);

static SupportFunc supports[] = {
    #if DBC_LIBRARY_WAYLAND_PRESENT
    dbc_wlSupported,
    #endif

    #if DBC_LIBRARY_XCB_PRESENT
    dbc_xcbSupported,
    #endif

    #if DBC_OS_WINDOWS
    dbc_mswinSupported,
    #endif

    NULL
};

static CreateFunc creates[] = {
    #if DBC_LIBRARY_WAYLAND_PRESENT
    dbc_wlSystemCreate,
    #endif

    #if DBC_LIBRARY_XCB_PRESENT
    dbc_xcbSystemCreate,
    #endif

    #if DBC_OS_WINDOWS
    dbc_mswinSystemCreate,
    #endif

    NULL
};

static DBCWindowAPI apis[] = {
    #if DBC_LIBRARY_WAYLAND_PRESENT
    DBC_WINDOWAPI_WAYLAND,
    #endif

    #if DBC_LIBRARY_WAYLAND_PRESENT
    DBC_WINDOWAPI_XCB,
    #endif

    #if DBC_OS_WINDOWS
    DBC_WINDOWAPI_WINDOWS,
    #endif

    DBC_WINDOWAPI_DONTCARE
};

static const char* names[] = {
    #if DBC_LIBRARY_WAYLAND_PRESENT
    "Wayland",
    #endif

    #if DBC_LIBRARY_WAYLAND_PRESENT
    "XCB",
    #endif

    #if DBC_OS_WINDOWS
    "Windows",
    #endif

    NULL
};



DBCOptWindowSystem dbc_windowSystemCreate(DBCAllocator* alloc, DBCWindowSystemContext* nullable ctx) {
    DBCWindowSystemContext context = {
        .api = ctx ? ctx->api : DBC_WINDOWAPI_DONTCARE,
        .maxEvents = ctx && ctx->maxEvents != 0 ? ctx->maxEvents : 256,
        .maxWindows = ctx && ctx->maxWindows != 0 ? ctx->maxWindows : 1,
    };

    ErrorCode code;

    #if DBC_OS_LINUX
    if (dbc_getEnv("RENDERDOC_CAPOPTS")) {
        DBC_WARN("Detected running renderdoc under Linux, requiring XCB backend");
        context.api = DBC_WINDOWAPI_XCB;
    }
    #endif

    if (context.api == DBC_WINDOWAPI_DONTCARE) {
        for(size_t i = 0; i < (sizeof(apis) / sizeof(apis[0])) - 1; i++) {
            if ((code = supports[i]())) { continue; }

            DBCWindowSystem* sys = creates[i](alloc, &context);
            if (!sys) {
                DBC_VERBOSE("{char*} failed to create", names[i]);
                continue;
            }

            if ((code = sys->vtable.init(sys, &context))) {
                DBC_VERBOSE("{char*} failed to init: {code}", names[i], code);
                continue;
            }

            return (DBCOptWindowSystem){
                .valid = true,
                .system = sys
            };
        }

        DBC_ERROR("All window systems backends failed to initialize");
        return (DBCOptWindowSystem){
            .code = ERR_NO_BACKEND
        };
    }
    else {
        for(size_t i = 0; i < (sizeof(apis) / sizeof(apis[0])) - 1; i++) {
            if (apis[i] == context.api) {
                if ((code = supports[i]())) { return (DBCOptWindowSystem){ .code = ERR_BAD_ENVIRON }; }

                DBCWindowSystem* sys = creates[i](alloc, &context);
                if (!sys) {
                    DBC_VERBOSE("{char*} failed to create", names[i]);
                    return (DBCOptWindowSystem){ .code = ERR_ALLOC_FAIL };
                }

                if ((code = sys->vtable.init(sys, &context))) {
                    DBC_VERBOSE("{char*} failed to init: {code}", names[i], code);
                    dbc_free(alloc, sys);
                    return (DBCOptWindowSystem){ .code = code };
                }

                return (DBCOptWindowSystem){
                    .valid = true,
                    .system = sys
                };
            }
        }

        return (DBCOptWindowSystem){
            .code = ERR_COMPILED_WITHOUT_SUPPORT
        };
    }
}

void dbc_windowSystemDestroy(DBCWindowSystem* system) {
    PARAM_CHECK(
        system,
        return;
    );

    DBCAllocator* a = system->allocator;
    system->vtable.deinit(system);
    dbc_free(a, system);
}
