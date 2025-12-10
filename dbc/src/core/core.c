#include "dbc/core/core.h"

#define DBC_INTERNAL
#include "dbc/core/allocator.h"
#include "dbc/core/log.h"
#include "dbc/system/network.h"
#include "dbc/window/window.h"

CPPGUARD

typedef ErrorCode (*Constructor)(void);
typedef ErrorCode (*Destructor)(void);

typedef struct {
    Constructor construct;
    Destructor destruct;
    bool callOnThread;
} Module;

static const Module modules[] = {
    {
        __dbc_constructor_memory,
        __dbc_destructor_memory,
        true
    },
    {
        __dbc_constructor_print,
        __dbc_destructor_print,
        false
    },
    {
        __dbc_constructor_log,
        __dbc_destructor_log,
        false
    },
    #if DBC_DEBUG
    {
        __dbc_constructor_debug,
        __dbc_destructor_debug,
        false
    },
    #endif
    /*
    {
        __dbc_constructor_window,
        __dbc_destructor_window,
        false
    },
    */
    {
        __dbc_constructor_network,
        __dbc_destructor_network,
        false
    }
};

static const size_t moduleCount = sizeof(modules) / sizeof(modules[0]);

static ErrorCode __dbc_init() {
    ErrorCode result;

    for (size_t i = 0; i < moduleCount; i++) {
        result = modules[i].construct();
        if (result != ERR_SUCCESS && result != ERR_SOFT_FAIL) { return result; }
    }

    #if DBC_SUPPRESS_EARLY_OUTPUT
    dbc_logSetLevel(DBC_CORE_LOG, DBC_CORE_LOG_LEVEL);
    #endif

    return ERR_SUCCESS;
}


static ErrorCode __dbc_deinit() {
    ErrorCode result;

    for (int64_t i = moduleCount - 1; i > -1 ; i--) {
        result = modules[i].destruct();
        if (result != ERR_SUCCESS && result != ERR_SOFT_FAIL) { return result; }
    }

    return ERR_SUCCESS;
}

static int storedArgc;
static char** storedArgv;

ErrorCode dbc_init(int argc, char** argv) {
    storedArgc = argc;
    storedArgv = argv;
    return __dbc_init();
}

ErrorCode dbc_deinit() {
    return __dbc_deinit();
}

int dbc_getStoredArgc() {
    return storedArgc;
}

const char* const* dbc_getStoredArgv() {
    return (const char* const*)storedArgv;
}

const char* dbc_errName(ErrorCode code) {
    switch (code) {
        case ERR_SUCCESS: return "ERR_SUCCESS";
        case ERR_ALLOC_FAIL: return "ERR_ALLOC_FAIL";
        case ERR_ILLEGAL_PARAMS: return "ERR_ILLEGAL_PARAMS";
        case ERR_SYSCALL_FAIL: return "ERR_SYSCALL_FAIL";
        case ERR_INVALID_STATE: return "ERR_INVALID_STATE";
        case ERR_LOGIC_TRAP: return "ERR_LOGIC_TRAP";
        case ERR_NOT_IMPLEMENTED: return "ERR_NOT_IMPLEMENTED";
        case ERR_STACK_OVERFLOW: return "ERR_STACK_OVERFLOW";
        case ERR_INSUFFICIENT_SPACE: return "ERR_INSUFFICIENT_SPACE";
        case ERR_TRY_AGAIN: return "ERR_TRY_AGAIN";
        case ERR_NO_MATCH: return "ERR_NO_MATCH";
        case ERR_ALLOC_UNSUITABLE: return "ERR_ALLOC_UNSUITABLE";
        case ERR_NOT_HANDLED: return "ERR_NOT_HANDLED";
        case ERR_FILE_EXISTS: return "ERR_FILE_EXISTS";
        case ERR_FILE_WRONG_TYPE: return "ERR_FILE_WRONG_TYPE";
        case ERR_NO_SUCH_SYMBOL: return "ERR_NO_SUCH_SYMBOL";
        case ERR_NO_ALLOCATOR: return "ERR_NO_ALLOCATOR";
        case ERR_BAD_ENVIRON: return "ERR_BAD_ENVIRON";
        case ERR_WRONG_TYPE: return "ERR_WRONG_TYPE";
        case ERR_CASCADING: return "ERR_CASCADING";
        case ERR_COMMAND_INVALID: return "ERR_COMMAND_INVALID";
        case ERR_COMMAND_UNKNOWN: return "ERR_COMMAND_UNKNOWN";
        case ERR_FILE_NOT_FOUND: return "ERR_FILE_NOT_FOUND";
        case ERR_SOFT_FAIL: return "ERR_SOFT_FAIL";
        case ERR_STREAM_CLOSED: return "ERR_STREAM_CLOSED";
        case ERR_PARSE_FAIL: return "ERR_PARSE_FAIL";
        case ERR_OPT_INVALID: return "ERR_OPT_INVALID";
        case ERR_END_OF_STREAM: return "ERR_END_OF_STREAM";
        case ERR_NOT_ALLOWED: return "ERR_NOT_ALLOWED";
        case ERR_AMBIGUOUS: return "ERR_AMBIGUOUS";
        case ERR_ALREADY_INIT: return "ERR_ALREADY_INIT";
        case ERR_NO_MATERIAL: return "ERR_NO_MATERIAL";
        case ERR_NO_SHADER: return "ERR_NO_SHADER";
        case ERR_NO_TEXTURE: return "ERR_NO_TEXTURE";
        case ERR_NO_MESH: return "ERR_NO_MESH";
        case ERR_NOT_SUPPORTED: return "ERR_NOT_SUPPORTED";
        case ERR_LIBRARY_CALL_FAIL: return "ERR_LIBRARY_CALL_FAIL";
        case ERR_NUMERIC_OVERFLOW: return "ERR_NUMERIC_OVERFLOW";
        case ERR_UNREACHABLE: return "ERR_UNREACHABLE";
        case ERR_NOT_INITIALIZED: return "ERR_NOT_INITIALIZED";
        case ERR_NO_DATA: return "ERR_NO_DATA";
        case ERR_CONTAINER_FAIL: return "ERR_CONTAINER_FAIL";
        case ERR_TIMEOUT: return "ERR_TIMEOUT";
        case ERR_COMPILED_WITHOUT_SUPPORT: return "ERR_COMPILED_WITHOUT_SUPPORT";
        case ERR_LIBRARY_NOT_FOUND: return "ERR_LIBRARY_NOT_FOUND";
        case ERR_LIBRARY_LOAD_FAILED: return "ERR_LIBRARY_LOAD_FAILED";
        case ERR_NO_BACKEND: return "ERR_NO_BACKEND";
        case ERR_COMPILATION_FAILED: return "ERR_COMPILATION_FAILED";
        case ERR_UNEXPECTED_DATA_END: return "ERR_UNEXPECTED_DATA_END";
        case ERR_IN_USE: return "ERR_IN_USE";
        case ERR_UNHANDLED_CASE: return "ERR_UNHANDLED_CASE";
        case ERR_ILLEGAL_INSTRUCTION: return "ERR_ILLEGAL_INSTRUCTION";
        case ERR_NO_FONT: return "ERR_NO_FONT";
        case ERR_INVALID_HARDWARE_DEVICE: return "ERR_INVALID_HARDWARE_DEVICE";
        case ERR_USE_AFTER_FREE: return "ERR_USE_AFTER_FREE";
        case ERR_WIN_ENCODING: return "ERR_WIN_ENCODING";
        case ERR_CONTEXT_REQUIRED: return "ERR_CONTEXT_REQUIRED";
        case ERR_NO_TEXT: return "ERR_NO_TEXT";
        case ERR_NO_GLYPH: return "ERR_NO_GLYPH";
        case ERR_OUT_OF_BOUNDS: return "ERR_OUT_OF_BOUNDS";
        case ERR_PUSH_DATA_MISMATCH: return "ERR_PUSH_DATA_MISMATCH";
        case ERR_UNSUPPORTED_SHADER_LANG: return "ERR_UNSUPPORTED_SHADER_LANG";
        case ERR_NO_COMPILER: return "ERR_NO_COMPILER";
        case ERR_NO_GPU_ALLOCATOR: return "ERR_NO_GPU_ALLOCATOR";
        case ERR_NO_SUITABLE_MEMORY: return "ERR_NO_SUITABLE_MEMORY";
        default: return "Unknown error code";
    }
}

CPPEND