#include "dbc/util/path.h"
#include "dbc/math/math.h"

ErrorCode dbc_pathExtensionArray(strview path, char* buffer, size_t maxWrite) {
    const char* end = path.data + path.len - 1;
    const char* baseEnd = end;

    while (end != path.data && *end != '.' && *end != '/') {
        end--;
    }

    if (*end != '.') {
        return ERR_NO_EXTENSION;
    }

    end++;
    size_t extLen = baseEnd - end + 1;

    memcpy(buffer, end, MIN(maxWrite, extLen));
    return ERR_SUCCESS;
}

ErrorCode dbc_pathExtensionBuffer(strview path, strbuf* buffer) {
    const char* end = path.data + path.len - 1;
    const char* baseEnd = end;

    while (end != path.data && *end != '.' && *end != '/') {
        end--;
    }

    if (*end != '.') {
        return ERR_NO_EXTENSION;
    }

    end++;
    size_t extLen = baseEnd - end + 1;

    return dbc_strbufAppendData(buffer, end, extLen);
}
