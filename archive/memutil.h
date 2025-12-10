#ifndef DBC_MEMUTIL_H
#define DBC_MEMUTIL_H

#include "dbc/core/core.h"

#define DBC_ARRSIZE(arr) (sizeof((arr)) / sizeof((arr[0])))
#define DBC_ARRAY_SET_EXPLICIT(array, len, val) for(size_t i = 0; i < len; i++) { (array)[i] = val; }
#define DBC_ARRAY_SET(array, val) DBC_ARRAY_SET_EXPLICIT(array, DBC_ARRSIZE(array), val)

#endif //DBC_MEMUTIL_H
