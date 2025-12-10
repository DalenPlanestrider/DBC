#ifndef DBC_WINDOWSYSTEM_H
#define DBC_WINDOWSYSTEM_H

#include "dbc/core/allocator.h"
#include "dbc/window/windowbase.h"

struct DBCWindowSystem;
typedef struct DBCWindowSystem DBCWindowSystem;

struct DBCWindowSystemVtable;
typedef struct DBCWindowSystemVtable DBCWindowSystemVtable;

typedef struct {
    DBCWindowAPI api; // Attempt to enforce a particular api. You'll get an ERR_BAD_ENVIRON if the api isn't available
    size_t maxEvents; // The max events a window can hold. Default: 256
    size_t maxWindows; // The max windows you can have open simultaneously. Default: 1
} DBCWindowSystemContext;

struct DBCWindowSystemVtable {
    ErrorCode (*init)(DBCWindowSystem* self, DBCWindowSystemContext* nullable ctx);
    void (*deinit)(DBCWindowSystem* self);
    DBCOptWindow (*windowCreate)(DBCWindowSystem* self, DBCWindowContext* nullable ctx);
    void (*windowDestroy)(DBCWindowSystem* self, DBCWindow* window);
};

struct DBCWindowSystem {
    DBCWindowAPI api;
    DBCWindowSystemVtable vtable;
    DBCAllocator* allocator;
};

typedef struct {
    bool valid;
    ErrorCode code;
    DBCWindowSystem* system;
} DBCOptWindowSystem;

DBCOptWindowSystem dbc_windowSystemCreate(DBCAllocator* alloc, DBCWindowSystemContext* nullable ctx);
void dbc_windowSystemDestroy(DBCWindowSystem* system);


#endif //DBC_WINDOWSYSTEM_H
