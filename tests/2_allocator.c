#include "dbc/allocator.h"


int testMallocator() {
    DBCAllocator mallocator;
    if (dbc_mallocatorInit(&mallocator)) { return 1; }
 
    void* mem = dbc_alloc(&mallocator, 10);
    if (!mem) { return 2; }

    memset(mem, 1, 10);

    dbc_free(&mallocator, mem);

    dbc_allocatorDeinit(&mallocator);
    return 0;
}

int testBump() {
    char buffer[64];
    DBCBump bump;
    if (dbc_bumpAllocator(&bump, buffer, sizeof(buffer))) { return 3; }

    void* mem = dbc_alloc(&bump, 10);
    if (!mem) { return 4; }

    memset(mem, 1, 10);

    // Ensure resetting works
    dbc_allocatorReset(&bump);
    mem = dbc_alloc(&bump, 10);
    if (!mem) { return 5; }

    memset(mem, 2, 10);


    // Ensure OOM works
    dbc_allocatorReset(&bump);

    mem = dbc_alloc(&bump, 1000);

    if (mem) { return 6; }
   
    dbc_allocatorDeinit(&bump);
    return 0;
}

int testArena() {
    DBCArena arena;
    if (dbc_arenaAllocator(&arena)) { return 7; }

    // Sequential small allocations
    void* m1 = dbc_alloc(&arena, 10);
    if (!m1) { return 8; }

    void* m2 = dbc_alloc(&arena, 20);
    if (!m2) { return 9; }

    void* m3 = dbc_alloc(&arena, 30);
    if (!m3) { return 10; }

    // Big allocation
    void* m4 = dbc_alloc(&arena, 8992);
    if (!m4) { return 11; }

    // Reset
    dbc_allocatorReset(&arena);
    
    dbc_allocatorDeinit(&arena);
    return 0;
}

int main() {
    int code = 0;

    if ((code = testMallocator())) { return code; }
    if ((code = testBump())) { return code; }
    if ((code = testArena())) { return code; }

    return code;
}