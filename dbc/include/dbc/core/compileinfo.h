#ifndef DBC_COMPILEINFO_H
#define DBC_COMPILEINFO_H

#include "dbc/core/core.h"
#include "dbc/core/string.h"


#define DBC_COMPILEINFO_DBC_VERSION 1
#define DBC_COMPILEINFO_DBC_MODULE_LIST 2


typedef struct DBCCompileInfo DBCCompileInfo;

struct DBCCompileInfo {
    uint32_t type;
    void* next;
};

typedef struct DBCCompInfoVersion {
    uint32_t type;
    void* next;
    const char* version;
} DBCCompInfoVersion;


typedef struct DBCModuleCompilationInfo {
    strview libname;
    bool supported;
    bool staticallyLinked;
} DBCModuleCompilationInfo;

typedef struct DBCCompInfoModules {
    uint32_t type;
    void* next;
    size_t count;
    const DBCModuleCompilationInfo* modules;
} DBCCompInfoModules;

const DBCCompileInfo* dbc_getCompileInfo(void);

#endif //DBC_COMPILEINFO_H
