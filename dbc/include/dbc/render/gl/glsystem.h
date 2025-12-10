#ifndef DBC_GLSYSTEM_H
#define DBC_GLSYSTEM_H

#include "dbc/core/log.h"

ErrorCode dbc_glSystemSupported();
DBCOptPointer dbc_glSystemAllocate(DBCAllocator* alloc);

#endif