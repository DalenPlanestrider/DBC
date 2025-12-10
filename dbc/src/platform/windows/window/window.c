#include "dbc/window/window.h"

ErrorCode dbc_mswinSupported() {
    return ERR_SUCCESS;
}

DBCWindowSystem* dbc_mswinSystemCreate(DBCAllocator* alloc, DBCWindowSystemContext* context) {
    return NULL;
}
