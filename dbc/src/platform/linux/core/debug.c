#include "dbc/core/debug.h"
#include "dbc/core/log.h"
#include "dbc/system/file.h"

#include <dbc/math/math.h>

#if DBC_LIBRARY_BACKTRACE_PRESENT
#include <backtrace.h>

static struct backtrace_state* state = NULL;
static int full_callback(void *data, uintptr_t pc, const char* filename, int lineno, const char* function);
static void error_callback(void* data, const char* msg, int errnum);

// Take backtrace
DBCBacktrace* dbc_backtraceInit(DBCAllocator* nullable allocator) {
    if (!state) { return NULL; }

    DBCAllocator* a = allocator ? allocator : dbc_globalAllocator();
    DBC_ASSERT(dbc_notScratch(a), "It is illegal to pass the scratch allocator into functions")

    DBCBacktrace* trace = dbc_alloc(a, sizeof(DBCBacktrace));
    if (!trace) { return NULL; }
    memset(trace, 0, sizeof(*trace));
    trace->alloc = a;

    backtrace_full(state, 1, full_callback, error_callback, trace);
    return trace;
}

void dbc_backtraceDeinit(DBCBacktrace* trace) {
    if (!trace) { return; }

    for(int i = 0; i < trace->count; i++) {
        dbc_free(trace->alloc, trace->pointers[i]);
    }

    dbc_free(trace->alloc, trace);
}

static int full_callback(void *data, uintptr_t pc, const char* filename, int lineno, const char* function) {
    DBCBacktrace* trace = data;

    strbuf buf = dbc_strbufStack(4096);

    if (filename == NULL && lineno == 0 && function == NULL) { return 1; }

    if (trace->count < DBC_BACKTRACE_MAX) {
        if (filename) { dbc_strbufAppendCstr(&buf, filename); }
        else { dbc_strbufAppendCstr(&buf, "NULL"); }

        dbc_strbufAppendChar(&buf, ':');

        char numbuf[64];
        size_t len = dbc_format(numbuf, sizeof(numbuf) - 1, "{int}", lineno);
        numbuf[len] = '\0';

        dbc_strbufAppendCstr(&buf, numbuf);
        dbc_strbufAppendChar(&buf, ':');

        if (function) { dbc_strbufAppendCstr(&buf, function); }
        else { dbc_strbufAppendCstr(&buf, "NULL"); }

        if ((trace->pointers[trace->count] = dbc_strdupStrbuf(trace->alloc, &buf))) {
            trace->count++;
        }

        return 0;
    }

    return 1;
}

static void error_callback(void* data, const char* msg, int errnum) {

}



ErrorCode __dbc_constructor_debug() {
    state = backtrace_create_state(NULL, 0, error_callback, NULL);
    if (!state) { return ERR_LIBRARY_CALL_FAIL; }
    return ERR_SUCCESS;
}

ErrorCode __dbc_destructor_debug() {
    return ERR_SUCCESS;
}
#elif !DBC_UNHOSTED
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <execinfo.h>

DBCBacktrace* dbc_backtraceInit(DBCAllocator* nullable alloc) {
    DBCAllocator* a = alloc ? alloc : dbc_globalAllocator();

    DBCBacktrace* trace = dbc_alloc(a, sizeof(DBCBacktrace));
    if (!trace) { return NULL; }

    memset(trace, 0, sizeof(*trace));
    trace->alloc = a;

    void* syms[DBC_BACKTRACE_MAX];
    int count = backtrace(syms, DBC_BACKTRACE_MAX);
    if (count < 0) {
        dbc_free(a, trace);
        return NULL;
    }

    char** strs = backtrace_symbols(syms, count);
    for(size_t i = 0; i < count; i++) {
        trace->pointers[i] = dbc_strdupC(a, strs[i]);
    }

    free(strs);

    trace->count = count;
    return trace;
}

void dbc_backtraceDeinit(DBCBacktrace* trace) {
    if (!trace) { return; }

    for(size_t i = 0; i < trace->count; i++) {
        dbc_free(trace->alloc, trace->pointers[i]);
    }

    dbc_free(trace->alloc, trace);
}

ErrorCode __dbc_constructor_debug() { return ERR_SUCCESS; }
ErrorCode  __dbc_destructor_debug() { return ERR_SUCCESS; }

#endif



ErrorCode dbc_getMemoryMappings(DBCMemoryMapping* mappings, size_t* mappingCount, size_t max) {
    PARAM_CHECK(mappings && max, return ERR_ILLEGAL_PARAMS; )

    ErrorCode code = ERR_SUCCESS;

    DBC_SCRATCH_PUSH();
    strbuf content = dbc_strbufInit(dbc_scratchAllocator());

    DBCOptNumber onum = {0};
    DBCOptFile f;
    defer(f = dbc_fileOpen(dbc_sv("/proc/self/maps"), "r", NULL), dbc_fileClose(&f)) {
        onum = dbc_fileReadIntoStrbuf(&f, &content);
    }

    if (!onum.valid) {
        code = onum.code;
        goto end;
    }

    strtoken line = dbc_strtok(&content, "\n");

    size_t index = 0;

    while(line.len) {
        if (index == max) { code = ERR_INSUFFICIENT_SPACE; goto end; }

        uintptr_t start = 0;
        uintptr_t end = 0;

        ssize_t dashIndex = dbc_strfind((strview*)&line, "-");
        if (dashIndex == -1) { code = ERR_PARSE_FAIL; goto end; }

        size_t pow = 0;
        for(ssize_t i = dashIndex - 1; i >= 0; i--) {
            char digit = line.data[i];
            start += dbc_uintPowUptr(16, pow++) * dbc_hexDigitValue(digit);
        }

        ssize_t spaceIndex = dbc_strfindNext((strview*)&line, " ", dashIndex);
        if (spaceIndex == -1) { code = ERR_PARSE_FAIL; goto end; }

        pow = 0;
        for(ssize_t i = spaceIndex - 1; i > dashIndex; i--) {
            char digit = line.data[i];
            end += dbc_uintPowUptr(16, pow++) * dbc_hexDigitValue(digit);
        }

        uint8_t* s = (uint8_t*)start;
        uint8_t* e = (uint8_t*)end;

        ssize_t flagStart = spaceIndex + 1;

        DBCMemProtFlags protFlags = 0;
        for(ssize_t i = 0; i < 3; i++) {
            switch(line.data[flagStart + i]) {
                case 'r': protFlags |= DBC_MEMPROT_READ; break;
                case 'w': protFlags |= DBC_MEMPROT_WRITE; break;
                case 'x': protFlags |= DBC_MEMPROT_EXEC; break;
                default: break;
            }
        }

        mappings[index++] = (DBCMemoryMapping){
            .pageBegin = s,
            .pageEnd = e,
            .bytes = e - s,
            .pages =  (e - s) / DBC_PAGESIZE,
            .protFlags = protFlags,
        };

        line = dbc_strtokNext("\n", &line);
    }

end:
    if (mappingCount) { *mappingCount = index; }

    DBC_SCRATCH_POP();
    return code;
}

