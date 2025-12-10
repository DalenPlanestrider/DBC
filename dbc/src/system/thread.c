#include "dbc/system/thread.h"
#include "dbc/system/sysinfo.h"
#include "dbc/core/log.h"

#if 0
#if DBC_HAS_STDATOMIC

ErrorCode dbc_pointerChannelInit(DBCAllocator* alloc, size_t size, DBCPointerChannel* channelOut) {
    DBC_ASSERT(dbc_notScratch(alloc), "It is illegal to pass the scratch allocator into functions");

    channelOut->alloc = NULL;
    channelOut->pointers = NULL;
    channelOut->size = 0;

    atomic_init(&channelOut->head, 0);
    atomic_init(&channelOut->tail, 0);



    channelOut->pointers = dbc_alloc(alloc, sizeof(void*) * size);
    if (!channelOut->pointers) { return ERR_ALLOC_FAIL; }

    channelOut->size = size;
    channelOut->alloc = alloc;

    ErrorCode code;
    if ((code = dbc_semInit(&channelOut->pointerAvail, 0))) {
        dbc_free(alloc, channelOut->pointers);
        channelOut->pointers = NULL;
        return code;
    }

    return ERR_SUCCESS;
}

void dbc_pointerChannelDeinit(DBCPointerChannel* channel) {
    atomic_store_explicit(&channel->head, 0, memory_order_release);
    atomic_store_explicit(&channel->tail, 0, memory_order_release);

    dbc_semDeinit(&channel->pointerAvail);

    dbc_free(channel->alloc, channel->pointers);
    channel->size = 0;
    channel->alloc = NULL;
    channel->pointers = NULL;
}

ErrorCode dbc_pointerChannelPush(DBCPointerChannel* channel, void* ptr) {
    size_t curHead = atomic_load_explicit(&channel->head, memory_order_acquire);
    size_t curTail = atomic_load_explicit(&channel->tail, memory_order_acquire);
    size_t nextTail = (curTail + 1) % channel->size;

    if (nextTail == curHead) { return ERR_INSUFFICIENT_SPACE; }

    if (!atomic_compare_exchange_strong_explicit(&channel->tail, &curTail, nextTail, memory_order_acq_rel, memory_order_acquire)) {
        return ERR_TRY_AGAIN;
    }

    channel->pointers[curTail] = ptr;
    dbc_semPost(&channel->pointerAvail);

    return ERR_SUCCESS;
}

ErrorCode dbc_pointerChannelPop(DBCPointerChannel* channel, void** ptrOut) {
    size_t curHead = atomic_load_explicit(&channel->head, memory_order_acquire);
    size_t curTail = atomic_load_explicit(&channel->tail, memory_order_acquire);

    if (curHead == curTail) { return ERR_NO_DATA; }

    size_t nextHead = (curHead + 1) % channel->size;

    if (!atomic_compare_exchange_strong_explicit(&channel->head, &curHead, nextHead, memory_order_acq_rel, memory_order_acquire)) {
        return ERR_TRY_AGAIN;
    }

    *ptrOut = channel->pointers[curHead];

    return ERR_SUCCESS;
}

void dbc_pointerChannelWait(DBCPointerChannel* channel) {
    dbc_semWait(&channel->pointerAvail);
}


int32_t dbc_taskState(DBCTask* task) {
    return atomic_load_explicit(&task->state, memory_order_acquire);
}

bool dbc_taskEnded(DBCTask* task) {
    switch(dbc_taskState(task)) {
        case DBC_TASKSTATE_FAILED:
        case DBC_TASKSTATE_CANCELED:
        case DBC_TASKSTATE_COMPLETED:
            return true;
        default:
            return false;
    }
}

void dbc_taskSetState(DBCTask* task, int32_t state) {
   atomic_store_explicit(&task->state, state, memory_order_release);
}

static ErrorCode __dbc_dispatcherThread(ThreadID id, void* arg) {
    DBCTaskDispatcher* disp = arg;
    DBC_VERBOSE("Dispatcher thread TID {uint64_t} spawned", id);

    size_t channelID = id % disp->threadCount;
    DBCPointerChannel* channel = &disp->taskChannels[channelID];

    while(!atomic_load_explicit(&disp->barrier, memory_order_acquire)) { /* busy wait */ }

    if (atomic_load_explicit(&disp->shouldStop, memory_order_acquire)) {
        // Parent dispatcher had a whoopsie
        return ERR_INVALID_STATE;
    }

    // TODO: try polling the channel, after so many fails, sleep on the channel's semaphore

    const size_t maxFails = 50;
    bool sleep = false;
    size_t fails = 0;
    DBCTask* task = NULL;
    ErrorCode code;

    while(!atomic_load_explicit(&disp->shouldStop, memory_order_acquire)) {
        if (sleep) {
            sleep = false;
            dbc_pointerChannelWait(channel);
        }

        do {
            code = dbc_pointerChannelPop(channel, (void**)&task);
        } while(code == ERR_TRY_AGAIN);

        if (code == ERR_NO_DATA) {
            if (++fails >= maxFails) {
                sleep = true;
            }

            continue;
        }
        else {
            fails = 0;
        }

        if (!task) { continue; }

        dbc_taskSetState(task, DBC_TASKSTATE_RUNNING);
        task->code = task->func(task->data);

        if (task->code != ERR_SUCCESS && task->code != ERR_SOFT_FAIL) {
            dbc_taskSetState(task, DBC_TASKSTATE_FAILED);
        }
        else {
            dbc_taskSetState(task, DBC_TASKSTATE_COMPLETED);
        }
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_taskDispatcherInit(DBCTaskDispatcherCTX* nullable ctx, DBCTaskDispatcher* dispatcherOut) {
    dispatcherOut->alloc = NULL;
    dispatcherOut->taskChannels = NULL;
    dispatcherOut->threads = NULL;
    dispatcherOut->roundRobinIndex = 0;
    atomic_init(&dispatcherOut->shouldStop, false);
    atomic_init(&dispatcherOut->barrier, false);

    DBC_SCRATCH_PUSH();
    DBCSysCPU data = dbc_cpuInfo(dbc_scratchAllocator());

    DBCAllocator* a = ctx && ctx->alloc ? ctx->alloc : dbc_globalAllocator();
    size_t threadCount = ctx && ctx->threadCount > 0 ? ctx->threadCount : data.cores;
    size_t channelSize = ctx && ctx->channelSize > 0 ? ctx->channelSize : 100;

    if (threadCount == 0) {
        DBC_SCRATCH_POP();
        DBC_WARN("Failed to retrieve system core count, and thread count not provided. Can't create dispatcher");
        return ERR_INVALID_STATE;
    }

    dispatcherOut->alloc = a;
    dispatcherOut->threadCount = threadCount;

    if (!((dispatcherOut->threads = dbc_alloc(a, sizeof(DBCThread) * threadCount)))) {
        DBC_SCRATCH_POP();
        return ERR_ALLOC_FAIL;
    }

    if (!((dispatcherOut->taskChannels = dbc_alloc(a, sizeof(DBCPointerChannel) * threadCount)))) {
        dbc_free(a, dispatcherOut->threads);
        DBC_SCRATCH_POP();
        return ERR_ALLOC_FAIL;
    }

    ErrorCode code;
    for(size_t i = 0; i < threadCount; i++) {
        if ((code = dbc_pointerChannelInit(a, channelSize, &dispatcherOut->taskChannels[i]))) {
            for(size_t j = 0; j < i; j++) {
                dbc_pointerChannelDeinit(&dispatcherOut->taskChannels[i]);
            }

            dbc_free(a, dispatcherOut->threads);
            dbc_free(a, dispatcherOut->taskChannels);
            DBC_SCRATCH_POP();
            return code;
        }
    }

    DBCThreadContext tctx = {
        .arg = dispatcherOut
    };

    for(size_t i = 0; i < threadCount; i++) {
        if ((code = dbc_threadSpawn(__dbc_dispatcherThread, &tctx, &dispatcherOut->threads[i]))) {
            atomic_store_explicit(&dispatcherOut->shouldStop, true, memory_order_release);
            atomic_store_explicit(&dispatcherOut->barrier, true, memory_order_release);

            for(size_t j = 0; j < i; j++) {
                dbc_threadJoin(&dispatcherOut->threads[j]);
            }

            for(size_t j = 0; j < threadCount; j++) {
                dbc_pointerChannelDeinit(&dispatcherOut->taskChannels[j]);
            }

            dbc_free(a, dispatcherOut->threads);
            dbc_free(a, dispatcherOut->taskChannels);
            DBC_SCRATCH_POP();
            return code;
        }
    }

    atomic_store_explicit(&dispatcherOut->barrier, true, memory_order_release);

    DBC_SCRATCH_POP();
    return ERR_SUCCESS;
}

void dbc_taskDispatcherDeinit(DBCTaskDispatcher* dispatcher) {

}

ErrorCode dbc_taskDispatch(DBCTaskDispatcher* dispatcher, DBCTask* task) {
    DBCPointerChannel* chan = &dispatcher->taskChannels[dispatcher->roundRobinIndex];

    ErrorCode code;
    do {
        code = dbc_pointerChannelPush(chan, task);
    } while(code == ERR_TRY_AGAIN);

    if (code == ERR_SUCCESS) {
        dispatcher->roundRobinIndex = (dispatcher->roundRobinIndex + 1) % dispatcher->threadCount;
    }

    return code;
}

ErrorCode dbc_taskDispatchMulti(DBCTaskDispatcher* dispatcher, DBCTask** tasks, size_t count) {
    ErrorCode code;
    for(size_t i = 0; i < count; i++) {
        if ((code = dbc_taskDispatch(dispatcher, tasks[i]))) {
            return code;
        }
    }

    return ERR_SUCCESS;
}

#endif
#endif