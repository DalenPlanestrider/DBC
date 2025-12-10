#include "dbc/window/windowbase.h"
#include "dbc/window/windowsystem.h"

DBCOptWindow dbc_windowCreate(DBCWindowSystem* sys, DBCWindowContext* nullable ctx) {
    PARAM_CHECK(sys,
        return (DBCOptWindow){ .code = ERR_ILLEGAL_PARAMS };
    );

    return sys->vtable.windowCreate(sys, ctx);
}

void dbc_windowDestroy(DBCWindow* window) {
    PARAM_CHECK(window,
        return;
    );

    DBCWindowSystem* sys = window->parent;
    sys->vtable.windowDestroy(sys, window);
}

void dbc_windowPoll(DBCWindow* window) {
    PARAM_CHECK(window, return; );

    dbc_iobusPoll(window->bus);
}


size_t dbc_windowEventsQueued(DBCWindow* window) {
    return dbc_iobusQueued(window->bus);
}

DBCEventHeader* dbc_windowEventsPeek(DBCWindow* window) {
    return dbc_iobusPeek(window->bus);
}

void dbc_windowEventsConsume(DBCWindow* window) {
    dbc_iobusConsume(window->bus);
}