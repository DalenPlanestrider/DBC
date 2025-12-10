#ifndef DBC_WINDOWS_OS_H
#define DBC_WINDOWS_OS_H

#include "dbc/core/allocator.h"
#include "dbc/system/time.h"

#include <Windows.h>
#include <shlobj_core.h>
#include <shlwapi.h>

struct DBCWindowsPageHeader;
typedef struct DBCWindowsPageHeader DBCWindowsPageHeader;

struct DBCWindowsPageHeader {
    size_t count;
    void* next;
};

/** Convert a UTF-16 string to a UTF-8 one. Always null terminates the output.
 *
 * @param a The allocator to store the output string in
 * @param wstr The wide string
 * @param wstrLen The number of code units (not codepoints!) in the wide string, or -1 for read till null term
 * @param strOut The output string
 * @param strlenOut (optional) The number of bytes in the output string
 * @return ERR_SUCCESS - if it works
 * @return ERR_WIN_ENCODING - if windows can't convert it
 * @return ERR_ALLOC_FAIL - if allocation of the string fails
 */
static inline ErrorCode dbc_utf16To8(DBCAllocator* a, const wchar_t* wstr, int wstrLen, char** strOut, size_t* nullable strLenOut) {
    ErrorCode code = ERR_SUCCESS;

    DWORD chars = WideCharToMultiByte(CP_UTF8, 0, wstr, wstrLen, NULL, 0, NULL, NULL);
    if (chars == 0) {
        code = ERR_WIN_ENCODING;
        goto fail;
    }

    char* string = dbc_alloc(a, chars + 1);
    if (!string) {
        code = ERR_ALLOC_FAIL;
        goto fail;
    }

    if (WideCharToMultiByte(CP_UTF8, 0, wstr, wstrLen, string, chars, NULL, NULL) == 0) {
        dbc_free(a, string);
        code = ERR_WIN_ENCODING;
        goto fail;
    }

    string[chars] = '\0';
    *strOut = string;
    if (strLenOut) { *strLenOut = chars; }

    fail:
        if (code) {
            *strOut = NULL;
            if (strLenOut) { *strLenOut = 0; }
        }
    return code;
}

static inline ErrorCode dbc_utf8To16(DBCAllocator* a, const char* str, int strLen, wchar_t** wstrOut, size_t* nullable wstrLenOut) {
    ErrorCode code = ERR_SUCCESS;

    DWORD wchars = MultiByteToWideChar(CP_UTF8, 0, str, strLen, NULL, 0);
    if (wchars == 0) {
        code = ERR_WIN_ENCODING;
        goto fail;
    }

    wchar_t* wstr = dbc_alloc(a, (wchars + 1) * sizeof(wchar_t));
    if (!wstr) {
        code = ERR_ALLOC_FAIL;
        goto fail;
    }

    if (MultiByteToWideChar(CP_UTF8, 0, str, strLen, wstr, wchars) == 0) {
        dbc_free(a, wstr);
        code = ERR_WIN_ENCODING;
        goto fail;
    }

    wstr[wchars] = 0;
    *wstrOut = wstr;
    if (wstrLenOut) {
        *wstrLenOut = wchars;
    }

fail:
    if (code) {
        *wstrOut = NULL;
        if (wstrLenOut) { *wstrLenOut = 0; }
    }
    return code;
}

static inline ErrorCode dbc_windowsTimestampToLinuxTimestamp(const FILETIME* filetime, Timestamp* timestamp) {
    const uint64_t EPOCH_DIFFERENCE_NANOS = 11644473600000000000ULL;

    ULARGE_INTEGER uli;
    uli.LowPart = filetime->dwLowDateTime;
    uli.HighPart = filetime->dwHighDateTime;

    uint64_t nanos_since_1601 = uli.QuadPart * 100ULL;

    if (nanos_since_1601 < EPOCH_DIFFERENCE_NANOS) {
        return ERR_NUMERIC_OVERFLOW;  // Date is before Unix epoch
    }

    *timestamp = nanos_since_1601 - EPOCH_DIFFERENCE_NANOS;
    return ERR_SUCCESS;
}

#endif //DBC_WINDOWS_OS_H
