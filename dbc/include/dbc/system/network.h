#ifndef DBC_NETWORK_H
#define DBC_NETWORK_H

#include "dbc/core/allocator.h"
#include "dbc/core/stream.h"
#include "dbc/core/string.h"

CPPGUARD

typedef DBCOptStream DBCOptSocket;

typedef enum DBCSocketProto {
    DBC_PROTO_TCP,
    DBC_PROTO_UDP,
    DBC_PROTO_QUIC
} DBCSocketProto;

typedef enum DBCSocketDomain {
    DBC_SOCK_IPV4,
    DBC_SOCK_IPV6,
    DBC_SOCK_UNIX
} DBCSocketDomain;

typedef enum DBCSocketType {
    DBC_SOCK_NONE,
    DBC_SOCK_LISTEN,
    DBC_SOCK_CONNECTED,
    DBC_SOCK_SPAWNED
} DBCSocketType;

typedef struct DBCSocketContext {
    DBCAllocator* allocator;
    bool nonBlocking;           // default: false
    DBCSocketProto protocol;    // default: TCP
    DBCSocketDomain domain;     // default: IPV4
    bool resuseAddr;            // default: false

    bool useSSL;                // default: false
    struct {
        struct {
            strview cert;
            strview key;
        } path;
        struct {
            void* certData;
            void* keyData;
            size_t certLen;
            size_t keyLen;
        } data;
    } ssl;
} DBCSocketContext;

DBCOptSocket dbc_socketListen(uint16_t port, const char* nullable interfacename, DBCSocketContext* nullable ctx);
DBCOptSocket dbc_socketAccept(DBCOptSocket* listeningSocket);

DBCOptSocket dbc_socketConnect(const char* address, uint16_t port, DBCSocketContext* nullable ctx);

void dbc_socketClose(DBCOptSocket* socket);
DBCOptNumber dbc_socketRead(DBCOptSocket* socket, void* buf, size_t maxRead);
DBCOptNumber dbc_socketWrite(DBCOptSocket* socket, const void* buf, size_t maxWrite);

#ifdef DBC_INTERNAL
ErrorCode __dbc_constructor_network(void);
ErrorCode __dbc_destructor_network(void);
#endif

CPPEND

#endif //DBC_NETWORK_H