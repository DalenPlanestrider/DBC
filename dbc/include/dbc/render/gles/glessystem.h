#ifndef DBC_GLESSYSTEM_H
#define DBC_GLESSYSTEM_H

#include "dbc/core/log.h"

ErrorCode dbc_glesSystemSupported();
DBCOptPointer dbc_glesSystemAllocate(DBCAllocator* alloc);

#endif