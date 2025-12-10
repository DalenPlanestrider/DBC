#include "dbc/core/debug.h"
#include "dbc/platform/windows/system/os.h"
#include "dbc/core/log.h"
#include <dbghelp.h>

#define MAX_NAME_LEN 512


DBCBacktrace* dbc_backtraceInit(DBCAllocator* nullable alloc) {
    if (!alloc) {
        alloc = dbc_globalAllocator();
    }

    DBCBacktrace* trace = dbc_alloc(alloc, sizeof(DBCBacktrace));
    if (!trace) {
        return NULL;
    }

    memset(trace, 0, sizeof(DBCBacktrace));
    trace->alloc = alloc;

    void* stack[DBC_BACKTRACE_MAX] = {0};
    WORD frames = CaptureStackBackTrace(0, DBC_BACKTRACE_MAX, stack, NULL);

    trace->count = frames;

    SYMBOL_INFO* symbol = dbc_alloc(alloc, sizeof(SYMBOL_INFO) + (MAX_NAME_LEN * sizeof(char)));
    if (!symbol) {
        dbc_free(alloc, trace);
        return NULL;
    }

    memset(symbol, 0, sizeof(SYMBOL_INFO) + (MAX_NAME_LEN * sizeof(char)));
    symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
    symbol->MaxNameLen = MAX_NAME_LEN;

    HANDLE process = GetCurrentProcess();

    for (size_t i = 0; i < frames; i++) {
        DWORD64 address = (DWORD64)stack[i];
        BOOL got_symbol = SymFromAddr(process, address, 0, symbol) == TRUE;

        DWORD displacement = 0;
        IMAGEHLP_LINE64 line;
        line.SizeOfStruct = sizeof(IMAGEHLP_LINE64);

        if (got_symbol && SymGetLineFromAddr64(process, address, &displacement, &line)) {
            char buffer[MAX_NAME_LEN * 2] = {0};
            size_t lineNo = line.LineNumber;
            dbc_format(buffer, sizeof(buffer), "{char*}:{size_t} {char*}", line.FileName, lineNo, symbol->Name);
            trace->pointers[i] = dbc_strdup(alloc, buffer);
        }
        else if (got_symbol) {
            trace->pointers[i] = dbc_strdup(alloc, symbol->Name);
        }
    }

    dbc_free(alloc, symbol);

    return trace;
}

void dbc_backtraceDeinit(DBCBacktrace* backtrace) {
    if (!backtrace) { return; }

    for (size_t i = 0; i < backtrace->count; i++) {
        dbc_free(backtrace->alloc, backtrace->pointers[i]);
    }

    dbc_free(backtrace->alloc, backtrace);
}

ErrorCode __dbc_constructor_debug(void) {
    SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS);

    HANDLE process = GetCurrentProcess();
    SymInitialize(process, NULL, TRUE);

    char searchPath[4096] = {0};

    SymGetSearchPath(process, searchPath, sizeof(searchPath));

    char newPath[4096] = {0};
    #if defined(DBC_PDB_PATH)
    dbc_format(newPath, sizeof(newPath), "{char*};{char*};srv*c:\\symbols*https://msdl.microsoft.com/download/symbols", searchPath, DBC_PDB_PATH);
    #else
    dbc_format(newPath, sizeof(newPath), "{char*};srv*c:\\symbols*https://msdl.microsoft.com/download/symbols", searchPath);
    #endif

    SymSetSearchPath(process, newPath);
    return ERR_SUCCESS;
}

ErrorCode __dbc_destructor_debug(void) {
    return ERR_SUCCESS;
}