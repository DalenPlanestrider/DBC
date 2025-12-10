#include "dbc/platform/windows/system/os.h"
#include "dbc/system/os.h"
#include "dbc/core/log.h"

DBCOptNumber dbc_stdoutWrite(const char* buf, size_t amt) {
    HANDLE hStdOut = GetStdHandle(STD_OUTPUT_HANDLE);

    if (hStdOut == INVALID_HANDLE_VALUE) {
        AllocConsole();
        hStdOut = GetStdHandle(STD_OUTPUT_HANDLE);

        if (hStdOut == INVALID_HANDLE_VALUE) {
            return (DBCOptNumber){
                .code = ERR_BAD_ENVIRON
            };
        }
    }

    DBC_SCRATCH_PUSH();

    int wideLen = MultiByteToWideChar(CP_UTF8, 0, buf, amt, NULL, 0);
    if (wideLen <= 0) {
        DBC_SCRATCH_POP();
        return (DBCOptNumber){
            .code = ERR_WIN_ENCODING
        };
    }

    wchar_t* wideStr = dbc_alloc(dbc_scratchAllocator(), (wideLen + 1) * sizeof(wchar_t));

    if (MultiByteToWideChar(CP_UTF8, 0, buf, amt, wideStr, wideLen) <= 0) {
        DBC_SCRATCH_POP();
        return (DBCOptNumber){
            .code = ERR_WIN_ENCODING
        };
    }

    wideStr[wideLen] = 0;

    WriteConsoleW(hStdOut, wideStr, wideLen, NULL, NULL);

    DBC_SCRATCH_POP();
    return (DBCOptNumber){
        .valid = true,
        .type = DBC_NUMBER_SIZE,
        .val = {
            .size = amt
        }
    };
}

DBCOptNumber dbc_stderrWrite(const char* buf, size_t amt) {
    HANDLE hStdErr = GetStdHandle(STD_ERROR_HANDLE);

    DBC_SCRATCH_PUSH();

    int wideLen = MultiByteToWideChar(CP_UTF8, 0, buf, amt, NULL, 0);
    if (wideLen <= 0) {
        DBC_SCRATCH_POP();
        return (DBCOptNumber){
            .code = ERR_WIN_ENCODING
        };
    }

    wchar_t* wideStr = dbc_alloc(dbc_scratchAllocator(), (wideLen + 1) * sizeof(wchar_t));

    if (MultiByteToWideChar(CP_UTF8, 0, buf, amt, wideStr, wideLen) <= 0) {
        DBC_SCRATCH_POP();
        return (DBCOptNumber){
            .code = ERR_WIN_ENCODING
        };
    }

    WriteConsoleW(hStdErr, wideStr, wideLen, NULL, NULL);

    DBC_SCRATCH_POP();
    return (DBCOptNumber){
        .valid = true,
        .type = DBC_NUMBER_SIZE,
        .val = {
            .size = amt
        }
    };
}

DBCOptNumber dbc_stdinRead(char* buf, size_t amt) {
    ErrorCode code = ERR_SUCCESS;
    DBC_SCRATCH_PUSH();

    HANDLE hStdIn = GetStdHandle(STD_INPUT_HANDLE);
    if (hStdIn == INVALID_HANDLE_VALUE) {
        code = ERR_SYSCALL_FAIL;
        goto fail;
    }

    wchar_t* wideBuf = dbc_alloc(dbc_scratchAllocator(), sizeof(wchar_t) * amt);
    if (!wideBuf) {
        code = ERR_ALLOC_FAIL;
        goto fail;
    }

    DWORD charsRead = 0;
    BOOL success = ReadConsoleW(hStdIn, wideBuf, (DWORD)amt, &charsRead, NULL);

    if (!success) {
        code = ERR_SYSCALL_FAIL;
        goto fail;
    }

    int bytesNeeded = WideCharToMultiByte(CP_UTF8, 0, wideBuf, charsRead, NULL, 0, NULL, NULL);
    if (bytesNeeded <= 0 || (size_t)bytesNeeded > amt) {
        code = ERR_WIN_ENCODING;
        goto fail;
    }

    int bytesWritten = WideCharToMultiByte(CP_UTF8, 0, wideBuf, charsRead, buf, (int)amt, NULL, NULL);

    DBC_SCRATCH_POP();

    if (bytesWritten <= 0) {
        code = ERR_WIN_ENCODING;
        goto fail;
    }

    return (DBCOptNumber){
        .valid = true,
        .type = DBC_NUMBER_SIZE,
        .val.size = bytesWritten
    };
fail:
    DBC_SCRATCH_POP();
    return (DBCOptNumber){
        .code = code
    };
}

static size_t pageSize = 0;

void* dbc_pageAlloc(size_t count) {
    void* page = VirtualAlloc(NULL, dbc_pageSize() * count, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!page) { return NULL; }

    DBCWindowsPageHeader* pageHeader = (DBCWindowsPageHeader*)page;
    pageHeader->count = count;
    pageHeader->next = NULL;

    pageHeader++;

    return pageHeader;
}

void dbc_pageFree(void* page) {
    DBCWindowsPageHeader* pageHeader = (DBCWindowsPageHeader*)page;
    pageHeader--;

    if (!VirtualFree(pageHeader, 0, MEM_RELEASE)) {
        DBC_WARN("VirtualFree failed - page leaked");
    }
}

size_t dbc_pageSize(void) {
    if (pageSize == 0) {
        SYSTEM_INFO sysInfo;
        GetSystemInfo(&sysInfo);
        pageSize = sysInfo.dwPageSize;
    }

    return pageSize;
}

size_t dbc_pageOverhead() {
    return sizeof(DBCWindowsPageHeader);
}

void* dbc_pageNext(void* page) {
    DBCWindowsPageHeader* pageHeader = (DBCWindowsPageHeader*)page;
    pageHeader--;

    return pageHeader->next ? ((DBCWindowsPageHeader*)pageHeader->next) + 1 : NULL;
}

size_t dbc_pageAllocCount(void* page) {
    DBCWindowsPageHeader* pageHeader = (DBCWindowsPageHeader*)page;
    pageHeader--;

    return pageHeader->count;
}

void dbc_pageChain(void* start, void* next) {
    DBCWindowsPageHeader* p1 = (DBCWindowsPageHeader*)start;
    DBCWindowsPageHeader* p2 = (DBCWindowsPageHeader*)next;

    p1--;
    p2--;

    while (p1->next) {
        p1 = p1->next;
    }

    p1->next = p2;
}

void* dbc_pageByIndex(void* page, size_t index) {
    DBCWindowsPageHeader* pageHeader = (DBCWindowsPageHeader*)page;
    pageHeader--;

    DBCWindowsPageHeader* cur = pageHeader;

    size_t curPos = 0;
    while (curPos < index && cur) {
        cur = cur->next;
        curPos++;
    }

    return cur;
}

DBC_NORETURN void dbc_exit(int code) noexcept {
    exit(code);
}