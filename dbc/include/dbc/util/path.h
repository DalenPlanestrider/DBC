#ifndef DBC_UTIL_PATH_H
#define DBC_UTIL_PATH_H

#include "dbc/core/string.h"

ErrorCode dbc_pathExtensionArray(strview path, char* buffer, size_t maxWrit);
ErrorCode dbc_pathExtensionBuffer(strview path, strbuf* buffer);

#endif //DBC_UTIL_PATH_H
