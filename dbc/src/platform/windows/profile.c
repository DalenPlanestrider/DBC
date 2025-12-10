GPPGUARD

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

    strncpy(prof.name, name, sizeof(prof.name) - 1);

    prof.elapsed = dbc_alloc(a, prof.cap * sizeof(LARGE_INTEGER));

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
    QueryPerformanceCounter(&prof->begin);
    return ERR_SUCCESS;
}

ErrorCode dbc_profEnd(DBCProf* prof) {
    LARGE_INTEGER end;
    QueryPerformanceCounter(&end);

    LARGE_INTEGER diff;
    diff.QuadPart = end.QuadPart - prof->start.QuadPart;

    if (prof->count >= prof->cap) {
        size_t newSize = prof->cap * 2;
        LARGE_INTEGER* newArray = dbc_realloc(prof->alloc, prof->elapsed, newSize * sizeof(LARGE_INTEGER));

        if (!newArray) {
            return ERR_ALLOC_FAIL;
        }

        prof->cap = newSize;
        prof->elapsed = newArray;
    }

    prof->elapsed[prof->count] = diff;
    prof->count++;
    return ERR_SUCCESS;
}


double dbc_profAverage(DBCProf* prof) {
    double seconds = 0.0;

    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);

    for(size_t i = 0; i < prof->count; i++) {jl
        seconds += ((double)prof->elapsed[i].QuadPart) / (double)frequency.QuadPart;
    }

    return prof->count == 0 ? 0.0 : seconds / prof->count;
}

CPPEND