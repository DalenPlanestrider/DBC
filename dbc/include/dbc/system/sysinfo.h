#ifndef DBC_SYSINFO_H
#define DBC_SYSINFO_H

#include "dbc/core/string.h"

CPPGUARD

#define DBC_CPU_HYPERHTREAD     0x01
#define DBC_CPU_PCORES          0x02
#define DBC_CPU_MMX             0x04
#define DBC_CPU_SSE             0x08
#define DBC_CPU_SSE2            0x10
#define DBC_CPU_SSE3            0x20
#define DBC_CPU_SSE4            0x40
#define DBC_CPU_AVX             0x80
#define DBC_CPU_AVX2            0x100
#define DBC_CPU_AVX512          0x200
#define DBC_CPU_VTX             0x400

typedef struct DBCSysCPU_t {
    ErrorCode code;
    DBCAllocator* alloc;
    str* name;
    ssize_t cores;
    ssize_t cacheL1;
    ssize_t cacheL2;
    ssize_t cacheL3;
    uint64_t featureFlags;
} DBCSysCPU;

DBCSysCPU dbc_cpuInfo(DBCAllocator* nullable alloc);
void dbc_cpuInfoDeinit(DBCSysCPU* info);

typedef struct DBCOS_t {
    ErrorCode code;
    DBCAllocator* alloc;
    str* name;
    str* family;
    str* version;
} DBCOS;

DBCOS dbc_osInfo(DBCAllocator* nullable alloc);
void dbc_osInfoDeinit(DBCOS* info);

CPPEND
#endif //DBC_SYSINFO_H