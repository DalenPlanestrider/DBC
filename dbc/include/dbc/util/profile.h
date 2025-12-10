#ifndef DBC_PROFILE_H
#define DBC_PROFILE_H

#include "dbc/core/allocator.h"


#if DBC_POSIX

#include <time.h>

CPPGUARD
typedef struct DBCProf_t {
    ErrorCode code;
    DBCAllocator* alloc;
    char name[32];
    struct timespec start;
    struct timespec* elapsed;
    size_t count;
    size_t cap;
} DBCProf;
CPPEND

#elif DBC_OS_WINDOWS

#include <profileapi.h>

CPPGUARD
typedef struct DBCProf_t {
    ErrorCode code;
    DBCAllocator* alloc;
    char name[32];
    LARGE_INTEGER start;
    LARGE_INTEGER* elapsed;
    size_t count;
    size_t cap;
} DBCProf;
CPPEND
#endif

CPPGUARD
DBCProf dbc_profInit(const char* name, DBCAllocator* nullable alloc);
void dbc_profDeinit(DBCProf* prof);

ErrorCode dbc_profBegin(DBCProf* prof);
ErrorCode dbc_profEnd(DBCProf* prof);

DBCProf dbc_profInit(const char* name, DBCAllocator* nullable alloc);
void dbc_profDeinit(DBCProf* prof);

ErrorCode dbc_profBegin(DBCProf* prof);
ErrorCode dbc_profEnd(DBCProf* prof);
double dbc_profAverage(DBCProf* prof);

#define profile(name) defer(dbc_profBegin(name), dbc_profEnd(name))

CPPEND
#endif
