#ifndef DBC_LINUX_NETWORK_H
#define DBC_LINUX_NETWORK_H

#include "dbc/system/network.h"
#include "dbc/system/file.h"
#include "dbc/platform/linux/lib/openssl.h"


typedef struct DBCLinuxSocket {
    DBCAllocator* allocator;

    DBCSocketProto proto;
    DBCSocketDomain domain;
    bool blocking;
    DBCSocketType sockType;

    int fd;

    #if DBC_LIBRARY_OPENSSL_PRESENT
    SSL* ssl;
    #else
    void* padding1;
    #endif

} DBCLinuxSocket;

#endif //DBC_LINUX_NETWORK_H
