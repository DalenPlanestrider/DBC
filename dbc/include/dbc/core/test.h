#ifndef DBC_TEST_H
#define DBC_TEST_H

#define DBC_ENABLE_LOGGING 1 // Enable logging even in release, cause that's kinda what testing is for

#include "dbc/core/core.h"
#include "dbc/core/string.h"
#include "dbc/core/log.h"
#include "dbc/system/thread.h"

#ifndef DBC_TEST_THREAD_COUNT
    #define DBC_TEST_THREAD_COUNT 1
#endif

#if !defined(DBC_COMPILER_CLANG) && !defined(DBC_COMPILER_GCC)
#error "GCC/Clang required for testing"
#endif

thread_local static char __dbc_failureBuffer[1024] = {0};
thread_local static ErrorCode __dbc_failureCode = ERR_SUCCESS;

struct DBCTest;
typedef struct DBCTest DBCTest;
struct DBCTest {
    strview name;
    void (*testfunc)(void);
    size_t failureCount;
    DBCTest* next;
    DBCTest* prev;
};

static DBCTest* __dbc_testHead = NULL;

#define funcname(fnname) test_ ## fnname
#define casename(fnname) test_case_ ## fnname
#define regisname(fnname) register_test_ ## fnname

#define TEST(fnname) \
    static void funcname(fnname)(void); \
    static DBCTest casename(fnname) = { \
        .name = dbc_sv(DBC_STRING(fnname)), \
        .testfunc = funcname(fnname), \
        .failureCount = 0, \
        .next = NULL, \
        .prev = NULL, \
    }; \
    __attribute__((constructor)) static void regisname(fnname)(void) { \
        casename(fnname).next = __dbc_testHead; \
        if (__dbc_testHead != NULL) { __dbc_testHead->prev = &casename(fnname); } \
        __dbc_testHead = &casename(fnname); \
    } \
    static void funcname(fnname)(void)


DBC_FORCE_INLINE static void __dbc_printTest(DBCTest* test) {
    if (__dbc_failureCode) {
        if (__dbc_failureCode == ERR_SOFT_FAIL) {
            if (__dbc_failureBuffer[0] != '\0') {
                DBC_INFO("⬜ {strview} - skipped ({char*})", test->name, __dbc_failureBuffer);
            }
            else {
                DBC_INFO("⬜ {strview} - skipped", test->name);
            }
        }
        else {
            DBC_INFO("❌ {strview} - {code} - {char*}", test->name, __dbc_failureCode, __dbc_failureBuffer);
        }
    }
    else {
        DBC_INFO("✅ {strview}", test->name);
    }
}

DBC_FORCE_INLINE static void __dbc_runTestsSinglethreaded(void) {
    DBCTest* start = __dbc_testHead;
    DBCTest* end = start;
    while(end->next) { end = end->next; }

    DBCTest* test = end;

    while(test) {
        __dbc_failureCode = ERR_SUCCESS;
        memset(__dbc_failureBuffer, 0, sizeof(__dbc_failureBuffer));
        test->testfunc();
        __dbc_printTest(test);
        test = test->prev;
    }
}

static ErrorCode __dbc_mtdispatch(ThreadID tid, void* arg) {
    DBCTest* test = arg;

    DBC_VERBOSE("Thread {uint64_t} started", tid);

    while(test) {
        __dbc_failureCode = ERR_SUCCESS;
        memset(__dbc_failureBuffer, 0, sizeof(__dbc_failureBuffer));
        test->testfunc();
        __dbc_printTest(test);
        test = test->next;
    }

    DBC_VERBOSE("Thread {uint64_t} ended", tid);
}

DBC_FORCE_INLINE static void __dbc_runTestsMultithreaded(void) {
    DBCTest* queues[DBC_TEST_THREAD_COUNT] = {0};
    size_t idx = 0;

    DBCTest* start = __dbc_testHead;
    DBCTest* end = start;
    while (end->next) { end = end->next; }

    DBCTest* cur = end;
    DBCTest* next = NULL;

    while(cur) {
        next = cur->prev;

        cur->prev = NULL;
        cur->next = queues[idx];

        if (queues[idx]) { queues[idx]->prev = cur; }

        queues[idx] = cur;
        idx = (idx + 1) % arraylen(queues);
        cur = next;
    }

    DBCThread threads[DBC_TEST_THREAD_COUNT] = {0};

    ErrorCode code;
    for(size_t i = 0; i < arraylen(threads); i++) {
        DBCThreadContext ctx = {
            .arg = queues[i]
        };

        code = dbc_threadSpawn(__dbc_mtdispatch, &ctx , &threads[i]);
        DBC_ASSERT(code == ERR_SUCCESS, "Failed to create thread: {code}", code);
    }

    for(size_t i = 0; i < arraylen(threads); i++) {
        dbc_threadJoin(threads[i]);
        dbc_threadDeinit(threads[i]);
    }
}

static inline void dbc_runTests(void) {
    size_t testCount = 0;
    DBCTest* start = __dbc_testHead;

    while(start) {
        testCount++;
        start = start->next;
    }

    dbc_print("Running {size_t} tests", testCount);

    #if DBC_TEST_THREAD_COUNT == 1
    __dbc_runTestsSinglethreaded();
    #elif DBC_TEST_THREAD_COUNT > 1
    __dbc_runTestsMultithreaded();
    #else
    #error "Not a legal thread count. Threads must be >= 1"
    #endif
}

DBC_FORCE_INLINE static void __dbc_runMultiTestsSinglethreaded(size_t iterations, ErrorCode(*setup)(), ErrorCode(*cleanup)()) {
    DBCTest* start = __dbc_testHead;
    DBCTest* end = start;
    while(end->next) { end = end->next; }

    ErrorCode code;

    for(size_t i = 0; i < iterations; i++) {
        if (setup) {
            DBC_ASSERT(((code = setup())) == ERR_SUCCESS, "Failed setup: {code}", code);
        }

        DBCTest* test = end;

        while(test) {
            __dbc_failureCode = ERR_SUCCESS;
            memset(__dbc_failureBuffer, 0, sizeof(__dbc_failureBuffer));
            test->testfunc();
            if (__dbc_failureCode) { __dbc_printTest(test); }
            test = test->prev;
        }

        if (cleanup) {
            DBC_ASSERT(((code = cleanup())) == ERR_SUCCESS, "Failed cleanup: {code}", code);
        }
    }
}

DBC_FORCE_INLINE static void __dbc_runMultiTestsMultithreaded(size_t iterations, ErrorCode(*setup)(), ErrorCode(*cleanup)()) {
    DBCTest* queues[DBC_TEST_THREAD_COUNT] = {0};
    size_t idx = 0;

    DBCTest* start = __dbc_testHead;
    DBCTest* end = start;
    while (end->next) { end = end->next; }

    DBCTest* cur = end;
    DBCTest* next = NULL;

    while(cur) {
        next = cur->prev;

        cur->prev = NULL;
        cur->next = queues[idx];

        if (queues[idx]) { queues[idx]->prev = cur; }

        queues[idx] = cur;
        idx = (idx + 1) % arraylen(queues);
        cur = next;
    }

    ErrorCode code;
    for(size_t i = 0; i < iterations; i++) {
        if (setup) {
            DBC_ASSERT(((code = setup())) == ERR_SUCCESS, "Failed setup: {code}", code);
        }

        DBCThread threads[DBC_TEST_THREAD_COUNT] = {0};

        for(size_t j = 0; j < arraylen(threads); j++) {
            DBCThreadContext ctx = {
                .arg = queues[j]
            };

            code = dbc_threadSpawn(__dbc_mtdispatch, &ctx , &threads[j]);
            DBC_ASSERT(code == ERR_SUCCESS, "Failed to create thread: {code}", code);
        }

        for(size_t j = 0; j < arraylen(threads); j++) {
            dbc_threadJoin(threads[j]);
            dbc_threadDeinit(threads[j]);
        }

        if (cleanup) {
            DBC_ASSERT(((code = cleanup())) == ERR_SUCCESS, "Failed cleanup: {code}", code);
        }
    }
}

static inline void dbc_runMultiTest(size_t iterations, ErrorCode(*setup)(), ErrorCode(*cleanup)()) {
    #if DBC_TEST_THREAD_COUNT == 1
    __dbc_runMultiTestsSinglethreaded(iterations, setup, cleanup);
    #elif DBC_TEST_THREAD_COUNT > 1
    __dbc_runMultiTestsMultithreaded();
    #else
    #error "Not a legal thread count. Threads must be >= 1"
    #endif
}

#define ASSERT(cond, msg, ...) if (!(cond)) { \
    __dbc_failureCode = ERR_LOGIC_TRAP; \
    dbc_format(__dbc_failureBuffer, sizeof(__dbc_failureBuffer) - 1, msg, ##__VA_ARGS__); \
    return; \
}

#define SKIP __dbc_failureCode = ERR_SOFT_FAIL; return;
#define SKIP_REASON(msg) __dbc_failureCode = ERR_SOFT_FAIL; dbc_strncpyCstr(__dbc_failureBuffer, msg, sizeof(__dbc_failureBuffer)); return;

#ifndef DBC_TEST_NO_ENTRYPOINT
int main(int argc, char** argv) {
    dbc_init(argc, argv);
    DBC_SCRATCH_PUSH();
    dbc_runTests();
    DBC_SCRATCH_POP();
    dbc_deinit();
    return 0;
}
#endif

#endif //DBC_TEST_H
