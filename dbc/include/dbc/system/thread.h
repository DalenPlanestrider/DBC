#ifndef DBC_THREAD_H
#define DBC_THREAD_H

#include "dbc/core/core.h"
#include "dbc/core/allocator.h"

CPPGUARD

typedef uint64_t ThreadID;
typedef ErrorCode (*ThreadEntryPoint)(ThreadID id, void* arg);
typedef ErrorCode (*ThreadHook)(ThreadEntryPoint entry, ThreadID id, void* arg);

#define DBC_MAX_HOOKS 16

typedef struct DBCThreadContext {
    ThreadHook prehooks[DBC_MAX_HOOKS];
    ThreadHook posthooks[DBC_MAX_HOOKS];
    DBCAllocator* allocator;
    void* arg;
} DBCThreadContext;

typedef void* DBCThread;

typedef enum DBCThreadState {
    DBC_THREADSTATE_UNKNOWN,
    DBC_THREADSTATE_RUNNING,
    DBC_THREADSTATE_ENDED,
    DBC_THREADSTATE_YIELDED,
} DBCThreadState;


ErrorCode dbc_threadSpawn(ThreadEntryPoint function, DBCThreadContext* nullable ctx, DBCThread* threadOut);
ErrorCode dbc_threadJoin(DBCThread thread);
ErrorCode dbc_threadDetach(DBCThread thread);
DBCThreadState dbc_threadState(DBCThread thread);
void dbc_threadDeinit(DBCThread thread);
ErrorCode dbc_threadCode(DBCThread thread);

typedef void* DBCMutex;
typedef void* DBCSemaphore;
//typedef void* DBCBarrier;

typedef struct DBCSyncPrimitiveContext {
    DBCAllocator* allocator;

    union {
        struct { uint32_t initial_value; } sem;
        struct { bool locked; } mutex;
    } data;
} DBCSyncPrimitiveContext;

ErrorCode dbc_mutexInit(DBCSyncPrimitiveContext* nullable ctx, DBCMutex* mutex);
void dbc_mutexLock(DBCMutex mutex);
void dbc_mutexUnlock(DBCMutex mutex);
void dbc_mutexDeinit(DBCMutex mutex);

ErrorCode dbc_semInit(DBCSyncPrimitiveContext* nullable ctx, DBCSemaphore* semaphore);
void dbc_semPost(DBCSemaphore semaphore);
void dbc_semWait(DBCSemaphore semaphore);
void dbc_semDeinit(DBCSemaphore semaphore);

/*
ErrorCode dbc_barrierInit(DBCSyncPrimitiveContext* nullable ctx, DBCBarrier* barrier);
void dbc_barrierEnter(DBCBarrier barrier);
void dbc_barrierExit(DBCBarrier barrier);
void dbc_barrierReset(DBCBarrier barrier);
void dbc_barrierDeinit(DBCBarrier barrier);
*/


#if DBC_INTERNAL
ErrorCode dbc_threadenvConstruct();
ErrorCode dbc_threadenvDestroy();
#endif

/*
#if DBC_OS_LINUX
    #include "dbc/platform/linux/system/os.h"
    typedef union { pthread_mutex_t mut; } DBCMutex;
    typedef union { sem_t sem; } DBCSemaphore;
#elif DBC_OS_WINDOWS
    typedef union { void* mut; } DBCMutex;
    typedef union { void* sem; } DBCSemaphore;
#else
    #error "thread.h has no platform definition for Mutex/Semaphore"
#endif

ErrorCode dbc_mutexInit(DBCMutex* mutex);
void dbc_mutexDeinit(DBCMutex* mutex);
void dbc_mutexLock(DBCMutex* mutex);
void dbc_mutexUnlock(DBCMutex* mutex);

ErrorCode dbc_semInit(DBCSemaphore* sem, int count);
void dbc_semDeinit(DBCSemaphore* sem);
void dbc_semWait(DBCSemaphore* sem);
void dbc_semPost(DBCSemaphore* sem);




typedef struct DBCPointerChannel {
    DBCAllocator* alloc;
    void** pointers;
    size_t size;
    _Atomic size_t head;
    _Atomic size_t tail;
    DBCSemaphore pointerAvail;
} DBCPointerChannel;

ErrorCode dbc_pointerChannelInit(DBCAllocator* alloc, size_t size, DBCPointerChannel* channelOut);
void dbc_pointerChannelDeinit(DBCPointerChannel* channel);
ErrorCode dbc_pointerChannelPush(DBCPointerChannel* channel, void* ptr);
ErrorCode dbc_pointerChannelPop(DBCPointerChannel* channel, void** ptrOut);
void dbc_pointerChannelWait(DBCPointerChannel* channel);
//ErrorCode dbc_pointerChannelPushMulti(DBCPointerChannel* channel, void** ptrs, size_t count);

#define DBC_TASKSTATE_PENDING 0
#define DBC_TASKSTATE_RUNNING 1
#define DBC_TASKSTATE_CANCELED 2
#define DBC_TASKSTATE_FAILED 3
#define DBC_TASKSTATE_YIELDED 4
#define DBC_TASKSTATE_COMPLETED 5

typedef struct DBCTask {
    ErrorCode code;
    _Atomic int32_t state;
    ErrorCode (*func)(void* data);
    void* data;
} DBCTask;

int32_t dbc_taskState(DBCTask* task);
bool dbc_taskEnded(DBCTask* task);
void dbc_taskSetState(DBCTask* task, int32_t state);

typedef struct DBCTaskDispatcher {
    DBCAllocator* alloc;
    DBCPointerChannel* taskChannels;
    DBCThread* threads;
    size_t roundRobinIndex;
    size_t threadCount;
    _Atomic bool shouldStop;
    _Atomic bool barrier;
} DBCTaskDispatcher;

typedef struct {
    DBCAllocator* alloc;    // default: dbc_globalAllocator()
    size_t threadCount;     // default: system core count
    size_t channelSize;     // default: 100
} DBCTaskDispatcherCTX;

ErrorCode dbc_taskDispatcherInit(DBCTaskDispatcherCTX* nullable ctx, DBCTaskDispatcher* dispatcherOut);
void dbc_taskDispatcherDeinit(DBCTaskDispatcher* dispatcher);

ErrorCode dbc_taskDispatch(DBCTaskDispatcher* dispatcher, DBCTask* task);
ErrorCode dbc_taskDispatchMulti(DBCTaskDispatcher* dispatcher, DBCTask** tasks, size_t count);

*/
CPPEND

#endif //DBC_THREAD_H
