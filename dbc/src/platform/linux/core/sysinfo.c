#include "dbc/system/sysinfo.h"
#include "dbc/system/file.h"

CPPGUARD

ErrorCode dbc_parseCpuinfo(DBCSysCPU* info, const strbuf* cpuinfo) {
    const char* modelNameKey = "model name";
    size_t modelNameKeyLen = 10;

    size_t cpuInfoLen = dbc_strlenStrbuf(cpuinfo);

    strbuf valueBuf = dbc_strbufStack(2048);

    size_t i = 0;

    for(; i < cpuInfoLen - modelNameKeyLen; i++) {
        if (dbc_strnequalCToC(modelNameKey, cpuinfo->data + i, modelNameKeyLen)) {
            while(cpuinfo->data[i] != ':' && i < cpuInfoLen) { i++; }

            i++;

            while(cpuinfo->data[i] == ' ') { i++; }

            while(cpuinfo->data[i] != '\n' && i < cpuInfoLen) {
                dbc_strbufAppendChar(&valueBuf, cpuinfo->data[i]);
                i++;
            }

            break;
        }
    }

    info->name = dbc_strdupStrbuf(info->alloc, &valueBuf);

    dbc_strbufClear(&valueBuf);

    const char* cpuCoreKey = "cpu cores";
    size_t cpuCoreKeyLen = 9;

    for(; i < cpuInfoLen - cpuCoreKeyLen; i++) {
        if (dbc_strnequalCToC(cpuCoreKey, cpuinfo->data + i, cpuCoreKeyLen)) {
            while(cpuinfo->data[i] != ':' && i < cpuInfoLen) { i++; }

            i++;

            while(cpuinfo->data[i] == ' ') { i++; }

            while(cpuinfo->data[i] != '\n' && i < cpuInfoLen) {
                dbc_strbufAppendChar(&valueBuf, cpuinfo->data[i]);
                i++;
            }

            break;
        }
    }

    DBCOptNumberParse oparse = dbc_strToU64(dbc_strviewFromStrbuf(&valueBuf));
    if (!oparse.valid) {
        return oparse.code;
    }

    info->cores = oparse.value.u64;

    return ERR_SUCCESS;
}

DBCSysCPU dbc_cpuInfo(DBCAllocator* nullable alloc) {
    DBCAllocator* a = alloc ? alloc : dbc_globalAllocator();

    if (!a) { return (DBCSysCPU){ .code = ERR_NO_ALLOCATOR }; }

    DBCSysCPU info = {
        .alloc = a,
        .name = NULL,
        .cores = -1,
        .cacheL1 = -1,
        .cacheL2 = -1,
        .cacheL3 = -1,
        .featureFlags = 0
    };

    strbuf cpuinfo;
    defer(cpuinfo = dbc_strbufInit(a), dbc_strbufDeinit(&cpuinfo)) {
        DBCOptNumber res;

        DBCOptFile f;
        defer(f = dbc_fileOpen(dbc_sv("/proc/cpuinfo"), "r", NULL), dbc_fileClose(&f)) {
            while(true) {
                res = dbc_strbufReadFromStream(&cpuinfo, &f, 8192);
                if (!dbc_streamValidRead(res)) { break; }
            }
        }

        if (!dbc_streamValidClose(res)) {
            info.alloc = NULL;
            info.code = res.code;
        }
        else {
            info.code = dbc_parseCpuinfo(&info, &cpuinfo);
            if (info.code) { info.alloc = NULL; }
        }

    }

    return info;
}

void dbc_cpuInfoDeinit(DBCSysCPU* info) {
    if (!info || !info->alloc) { return; }

    dbc_free(info->alloc, info->name);
    memset(info, 0, sizeof(DBCSysCPU));
}

DBCOS dbc_osInfo(DBCAllocator* nullable alloc) {
    // TODO: implement querying OS info
    return (DBCOS){ .code =  ERR_NOT_IMPLEMENTED };
    DBCAllocator* a = alloc ? alloc : dbc_globalAllocator();

    if (!a) { return (DBCOS){ .code = ERR_NO_ALLOCATOR }; }

    DBCOS info = {
        .alloc = a
    };

    return info;
}

void dbc_osInfoDeinit(DBCOS* info) {
    if (!info || !info->alloc) { return; }

    dbc_free(info->alloc, info->name);
    dbc_free(info->alloc, info->family);
    dbc_free(info->alloc, info->version);
    memset(info, 0, sizeof(DBCOS));
}

CPPEND