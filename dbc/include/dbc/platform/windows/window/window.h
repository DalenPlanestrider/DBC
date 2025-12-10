#ifndef DBC_WINDOWS_WINDOW_H
#define DBC_WINDOWS_WINDOW_H

#include "dbc/window/windowsystem.h"

ErrorCode dbc_mswinSupported();
DBCWindowSystem* dbc_mswinSystemCreate(DBCAllocator* alloc, DBCWindowSystemContext* context);

#endif //DBC_WINDOWS_WINDOW_H
