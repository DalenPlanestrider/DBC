#define DBC_INTERNAL 1
#include "dbc/system/thread.h"
#include "dbc/core/log.h"

#include "dbc/platform/linux/system/os.h"

CPPGUARD

typedef struct {
    DBCAllocator* allocator;
    pthread_t thread;
    ThreadHook sysPrehook;
    ThreadHook sysPosthook;
    ThreadHook prehooks[DBC_MAX_HOOKS];
    ThreadHook posthooks[DBC_MAX_HOOKS];
    ErrorCode result;
    DBCThreadState state;
    void* arg;
    ThreadID tid;
    ThreadEntryPoint entry;
} LinuxThread;

#if DBC_HAS_STDATOMIC
_Atomic uint64_t nextTID = 1;

uint64_t getTID() {
    bool succ = false;
    uint64_t cur;

    do {
        cur = atomic_load_explicit(&nextTID, memory_order_acquire);
        succ = atomic_compare_exchange_weak_explicit(&nextTID, &cur, cur + 1, memory_order_acq_rel, memory_order_acquire);
    } while(!succ);

     return cur;
}
#else
uint64_t nextTID = 1;
pthread_mutex_t mutex;

uint64_t getTID() {
    pthread_mutex_lock(&mutex);
    uint64_t cur = nextTID;
    nextTID++;
    pthread_mutex_unlock(&mutex);

    return cur;
}
#endif

static void* linuxThreadEntryPoint(void* ptr) {
    dbc_threadenvConstruct();

    LinuxThread* thread = (LinuxThread*)ptr;
    thread->tid = getTID();

    if (thread->sysPrehook) {
        thread->sysPrehook(thread->entry, thread->tid, thread->arg);
    }

    for(size_t i = 0; i < sizeof(thread->prehooks) / sizeof(thread->prehooks[0]); i++) {
        if (!thread->prehooks[i]) { break; }
        thread->prehooks[i](thread->entry, thread->tid, thread->arg);
    }

    thread->state = DBC_THREADSTATE_RUNNING;
    thread->result = thread->entry(thread->tid, thread->arg);
    thread->state = DBC_THREADSTATE_ENDED;

    for(size_t i = 0; i < sizeof(thread->posthooks) / sizeof(thread->posthooks[0]); i++) {
        if (!thread->posthooks[i]) { break; }
        thread->posthooks[i](thread->entry, thread->tid, thread->arg);
    }

    if (thread->sysPosthook) {
        thread->sysPosthook(thread->entry, thread->tid, thread->arg);
    }

    dbc_threadenvDestroy();
    return NULL;
}


ErrorCode dbc_threadenvConstruct() {
    #if !DBC_HAS_STDATOMIC
    if (pthread_mutex_init(&mutex, NULL) != 0) {
        return ERR_SYSCALL_FAIL;
    }
    #endif

    return ERR_SUCCESS;
}

ErrorCode dbc_threadenvDestroy() {
    #if !DBC_HAS_STDATOMIC
    if (pthread_mutex_destroy(&mutex) != 0) {
        return ERR_SOFT_FAIL;
    }
    #endif

    return ERR_SUCCESS;
}


ErrorCode dbc_threadSpawn(ThreadEntryPoint function, DBCThreadContext* nullable ctx, DBCThread* threadOut) {
    DBCAllocator* alloc = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();
    if (!alloc) { return ERR_NO_ALLOCATOR; }
    //if (!dbc_allocatorHasTrait(alloc, DBC_ALLOCATOR_THREAD_SAFE)) { return ERR_ALLOC_UNSUITABLE; }

    DBC_ASSERT(dbc_notScratch(alloc), "It is illegal to pass the scratch allocator into functions");

    LinuxThread* thread = dbc_alloc(alloc, sizeof(LinuxThread));
    if (!thread) { return ERR_ALLOC_FAIL; }

    memset(thread, 0, sizeof(LinuxThread));

    thread->allocator = alloc;
    thread->arg = ctx && ctx->arg ? ctx->arg : NULL;
    thread->entry = function;

    if (ctx) {
        memcpy(&thread->prehooks, &ctx->prehooks, sizeof(ctx->prehooks));
        memcpy(&thread->posthooks, &ctx->posthooks, sizeof(ctx->posthooks));
    }

    if (pthread_create(&thread->thread, NULL, linuxThreadEntryPoint, thread) != 0) {
        dbc_free(alloc, thread);
        *threadOut = NULL;
        return ERR_SYSCALL_FAIL;
    }

    *threadOut = thread;
    return ERR_SUCCESS;
}

ErrorCode dbc_threadJoin(DBCThread thread) {
    if (!thread) { return ERR_ILLEGAL_PARAMS; }

    LinuxThread* t = thread;
    pthread_join(t->thread, NULL);

    return ERR_SUCCESS;
}

ErrorCode dbc_threadDetach(DBCThread thread) {
    if (!thread) { return ERR_ILLEGAL_PARAMS; }

    LinuxThread* t = thread;
    pthread_detach(t->thread);

    return ERR_SUCCESS;
}

DBCThreadState dbc_threadState(DBCThread thread) {
    if (!thread) { return ERR_ILLEGAL_PARAMS; }
    LinuxThread* t = thread;
    return t->state;
}

void dbc_threadDeinit(DBCThread thread) {
    if (!thread) { return; }
    LinuxThread* t = thread;
    dbc_free(t->allocator, t);
}

ErrorCode dbc_threadCode(DBCThread thread) {
    if (!thread) { return ERR_ILLEGAL_PARAMS; }
    LinuxThread* t = thread;
    return t->result;
}

typedef struct {
    DBCAllocator* allocator;
    pthread_mutex_t mut;
} LinuxMutex;

ErrorCode dbc_mutexInit(DBCSyncPrimitiveContext* nullable ctx, DBCMutex* mutex) {
    ErrorCode code = ERR_SUCCESS;
    DBCAllocator* a = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();

    LinuxMutex* mut = dbc_alloc(a, sizeof(LinuxMutex));
    if (!mut) {
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    mut->allocator = a;
    if (pthread_mutex_init(&mut->mut, NULL)) {
        code = ERR_SYSCALL_FAIL;
        goto end;
    }

    if (ctx && ctx->data.mutex.locked) {
        if (pthread_mutex_lock(&mut->mut)) {
            code = ERR_SYSCALL_FAIL;
        }
    }

end:
    if (code) {
        dbc_free(a, mut);
        *mutex = NULL;
    }
    else {
        *mutex = mut;
    }

    return code;
}

void dbc_mutexLock(DBCMutex mutex) {
    if (mutex) {
        pthread_mutex_lock(&((LinuxMutex*)mutex)->mut);
    }
}

void dbc_mutexUnlock(DBCMutex mutex) {
    if (mutex) {
        pthread_mutex_unlock(&((LinuxMutex*)mutex)->mut);
    }
}

void dbc_mutexDeinit(DBCMutex mutex) {
    if (mutex) {
        LinuxMutex* m = (LinuxMutex*)mutex;

        if (m->allocator) {
            pthread_mutex_destroy(&m->mut);
            dbc_free(m->allocator, m);
        }
    }
}

typedef struct {
    DBCAllocator* allocator;
    sem_t sem;
} LinuxSem;

ErrorCode dbc_semInit(DBCSyncPrimitiveContext* nullable ctx, DBCSemaphore* semaphore) {
    ErrorCode code = ERR_SUCCESS;
    DBCAllocator* a = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();
    uint32_t value = ctx ? ctx->data.sem.initial_value : 0;

    LinuxSem* sem = dbc_alloc(a, sizeof(LinuxSem));
    if (!sem) {
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    sem->allocator = a;
    if (sem_init(&sem->sem, 0, value)) {
        code = ERR_SYSCALL_FAIL;
        goto end;
    }

end:
    if (code) {
        dbc_free(a, sem);
        *semaphore = NULL;
        return code;
    }
    else {
        *semaphore = sem;
    }

    return code;
}

void dbc_semPost(DBCSemaphore semaphore) {
    if (semaphore) {
        sem_post(&((LinuxSem*)semaphore)->sem);
    }
}

void dbc_semWait(DBCSemaphore semaphore) {
    if (semaphore) {
        sem_wait(&((LinuxSem*)semaphore)->sem);
    }
}

void dbc_semDeinit(DBCSemaphore semaphore) {
    if (semaphore) {
        LinuxSem* s = (LinuxSem*)semaphore;

        sem_destroy(&s->sem);
        dbc_free(s->allocator, s);
    }
}

#if 0



ErrorCode dbc_mutexInit(DBCMutex* mutex) {
    static_assert(sizeof(struct DBCMut_t) >= sizeof(pthread_mutex_t), "Mutex container too small to hold a pthread_mutex_t");

    if (!mutex) { return ERR_ILLEGAL_PARAMS; }

    if (pthread_mutex_init((pthread_mutex_t*)mutex, NULL) ) {
        return ERR_SYSCALL_FAIL;
    }

    return ERR_SUCCESS;
}

void dbc_mutexDeinit(DBCMutex* mutex) {
    if (!mutex) { return; }
    pthread_mutex_destroy((pthread_mutex_t*)mutex);
}

void dbc_mutexLock(DBCMutex* mutex) {
    pthread_mutex_lock((pthread_mutex_t*)mutex);
}

void dbc_mutexUnlock(DBCMutex* mutex) {
    pthread_mutex_unlock((pthread_mutex_t*)mutex);
}


ErrorCode dbc_semInit(DBCSemaphore* sem, int count) {
    static_assert(sizeof(struct DBCSem_t) >= sizeof(sem_t), "Sem container too small to hold a sem_t");
    if (!sem) { return ERR_ILLEGAL_PARAMS; }

    if (sem_init((sem_t*)sem, 0, count) != 0) {
        return ERR_SYSCALL_FAIL;
    }

    return ERR_SUCCESS;
}

void dbc_semDeinit(DBCSemaphore* sem) {
    if (!sem) { return; }
    sem_destroy((sem_t*)sem);
}

void dbc_semWait(DBCSemaphore* sem) {
    if (!sem) { return; }
    sem_wait((sem_t*)sem);
}

void dbc_semPost(DBCSemaphore* sem) {
    if (!sem) { return; }
    sem_post((sem_t*)sem);
}
#endif

CPPEND
