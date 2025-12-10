#define NSEC_PER_SEC 1000000000
#define MSEC_PER_SEC 1000

#include "dbc/util/profile.h"
#include "dbc/core/allocator.h"
#include "dbc/core/string.h"
#include "dbc/math/math.h"

DBCProf dbc_profInit(const char* name, DBCAllocator* nullable alloc) {
    DBCAllocator* a = alloc ? alloc : dbc_globalAllocator();

    DBCProf prof = {
        .code = ERR_SUCCESS,
        .alloc = a,
        .name = { 0 },
        .cap = 100,
        .count = 0,
        .elapsed = NULL
    };

    dbc_strncpy(prof.name, name, sizeof(prof.name));
    prof.elapsed = dbc_alloc(a, prof.cap * sizeof(struct timespec));

    if (!prof.elapsed) {
        return (DBCProf){ .code = ERR_ALLOC_FAIL };
    }

    return prof;
}

void dbc_profDeinit(DBCProf* prof) {
    dbc_free(prof->alloc, prof->elapsed);
    memset(prof, 0, sizeof(DBCProf));
}

ErrorCode dbc_profBegin(DBCProf* prof) {
    clock_gettime(CLOCK_MONOTONIC, &prof->start);
    return ERR_SUCCESS;
}

ErrorCode dbc_profEnd(DBCProf* prof) {
    struct timespec end;
    clock_gettime(CLOCK_MONOTONIC, &end);

    size_t secDif = end.tv_sec - prof->start.tv_sec;
    size_t nsecDif = end.tv_nsec - prof->start.tv_nsec;

    if (prof->count >= prof->cap) {
        size_t newSize = prof->cap * 2;
        struct timespec* newArray = dbc_realloc(prof->alloc, prof->elapsed, newSize * sizeof(struct timespec));

        if (!newArray) {
            return ERR_ALLOC_FAIL;
        }

        prof->cap = newSize;
        prof->elapsed = newArray;
    }

    prof->elapsed[prof->count] = (struct timespec){ .tv_sec = secDif, .tv_nsec = nsecDif };
    prof->count++;
    return ERR_SUCCESS;
}


double dbc_profAverage(DBCProf* prof) {
    double seconds = 0.0;

    for(size_t i = 0; i < prof->count; i++) {
        seconds += (double)prof->elapsed[i].tv_sec;
        seconds += ((double)prof->elapsed[i].tv_nsec) / (double)NSEC_PER_SEC;
    }

    return prof->count == 0 ? 0.0 : seconds / (double)prof->count;
}
