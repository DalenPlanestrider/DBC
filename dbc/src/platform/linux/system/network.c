#include "dbc/system/network.h"
#include "dbc/core/string.h"
#include "dbc/system/os.h"
#include "dbc/core/log.h"

#include "dbc/platform/linux/system/network.h"
#include "dbc/platform/linux/system/os.h"

#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netdb.h>

SSL_CTX* sslCTX = NULL;
const SSL_METHOD* method = NULL;


static ErrorCode __dbc_loadOpenssl() {
    ErrorCode code;
    if ((code = dbc_libLoadOpenSSL())) {
        return code;
    }

    #if 1
    //OpenSSL does a lot of function calls via magic defines. Heres' the "correct"
    //code, which is expanded below, if you need to check the magic numbers

    SSL_library_init();
    OpenSSL_add_all_algorithms();
    SSL_load_error_strings();

    method = SSLv23_client_method();

    sslCTX = SSL_CTX_new(method);

    if (!sslCTX) {
        DBC_WARN("Failed to create SSL context");
        code = ERR_LIBRARY_CALL_FAIL;
        goto fail;
    }

    SSL_CTX_set_min_proto_version(sslCTX, TLS1_2_VERSION);
    SSL_CTX_set_max_proto_version(sslCTX, TLS1_3_VERSION);

    #else
    OPENSSL_init_ssl(0, NULL);
    OPENSSL_init_crypto(0x00000004L | 0x00000008L, NULL);
    OPENSSL_init_ssl(0x00200000L | 0x00000002L, NULL);

    method = TLS_client_method();
    ctx = SSL_CTX_new(method);

    if (!ctx) {
        DBC_WARN("Failed to create SSL context");
        code = ERR_LIBRARY_CALL_FAIL;
        goto fail;
    }

    SSL_CTX_ctrl(ctx, SSL_CTRL_SET_MIN_PROTO_VERSION, TLS1_2_VERSION, NULL);
    SSL_CTX_ctrl(ctx, SSL_CTRL_SET_MAX_PROTO_VERSION, TLS1_3_VERSION, NULL);
    #endif

    //openssl.SSL_CTX_set_cipher_list(openssl.ctx, "ALL:!aNULL:e!NULL");

    DBC_TRACE("OpenSSL TLS encryption backend loaded");

    return ERR_SUCCESS;
fail:
    if (sslCTX) {
        SSL_CTX_free(sslCTX);
    }

    return code;
}

ErrorCode __dbc_constructor_network() {
    return ERR_SUCCESS;
}

ErrorCode __dbc_destructor_network() {
    if (sslCTX) {
        SSL_CTX_free(sslCTX);
    }

    dbc_libUnloadOpenSSL();

    return ERR_SUCCESS;
}

static DBCOptNumber __dbc_socketRead(DBCOptStream* self, void* buf, size_t max) {
    if (!self->valid) { return (DBCOptNumber){ .code = ERR_STREAM_CLOSED }; }

    DBCLinuxSocket* s = self->data.pointer;

    if (s->ssl) {
        ssize_t amt = SSL_read(s->ssl, buf, max);

        if (amt <= 0) {
            return (DBCOptNumber){ .code = ERR_LIBRARY_CALL_FAIL };
        }

        return (DBCOptNumber){
            .valid = true,
            .type = DBC_NUMBER_SIZE,
            .val.size = amt
        };
    }
    else {
        ssize_t amt = read(s->fd, buf, max);

        if (amt == -1) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                return (DBCOptNumber){ .valid = true };
            }
            else {
                return (DBCOptNumber){ .code = ERR_SYSCALL_FAIL };
            }
        }

        return (DBCOptNumber){
            .valid = true,
            .type = DBC_NUMBER_SIZE,
            .val.size = amt
        };
    }

}

static DBCOptNumber __dbc_socketWrite(DBCOptStream* self, const void* buf, size_t max) {
    if (!self->valid) { return (DBCOptNumber){ .code = ERR_STREAM_CLOSED }; }

    DBCLinuxSocket* s = self->data.pointer;

    if (s->ssl) {
        ssize_t amt = SSL_write(s->ssl, buf, max);

        if (amt <= 0) {
            return (DBCOptNumber){ .code = ERR_LIBRARY_CALL_FAIL };
        }

        return (DBCOptNumber){
            .valid = true,
            .type = DBC_NUMBER_SIZE,
            .val.size = amt
        };
    }
    else {
        ssize_t amt = write(s->fd, buf, max);

        if (amt == -1) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                return (DBCOptNumber){ .valid = true };
            }
            else {
                return (DBCOptNumber){ .code = ERR_SYSCALL_FAIL };
            }
        }

        return (DBCOptNumber){
            .valid = true,
            .type = DBC_NUMBER_SIZE,
            .val.size = amt
        };
    }
}

static void __dbc_socketClose(DBCOptStream* self) {
    if (!self->valid) { return; }

    DBCLinuxSocket* s = self->data.pointer;

    if (s->ssl) {
        SSL_shutdown(s->ssl);
        SSL_free(s->ssl);
    }

    close(s->fd);
    dbc_free(s->allocator, s);

    self->data.pointer = NULL;
    self->valid = false;
    self->code = ERR_OPT_INVALID;
}

static bool __dbc_socketIsOpen(DBCOptStream* self) {
    return self->valid;
}


static DBCOptNumber __dbc_serverSocketRead(DBCOptStream* self, void* buf, size_t bytes) { return (DBCOptNumber){ .code = ERR_NOT_SUPPORTED }; }
static DBCOptNumber __dbc_serverSocketWrite(DBCOptStream* self, const void* buf, size_t bytes) { return (DBCOptNumber){ .code = ERR_NOT_SUPPORTED }; }
static bool __dbc_serverSocketIsOpen(DBCOptStream* self) { return self->valid; }
static void __dbc_serverSocketClose(DBCOptStream* self) {
    if (self->valid) {
        DBCLinuxSocket* s = self->data.pointer;
        if (s->ssl) {
            SSL_shutdown(s->ssl);
            SSL_free(s->ssl);
        }

        close(s->fd);
        dbc_free(s->allocator, s);

        self->data.pointer = NULL;
        self->valid = false;
        self->code = ERR_OPT_INVALID;
    }
}

DBCOptSocket dbc_socketListen(uint16_t port, const char* nullable interface, DBCSocketContext* nullable ctx) {
    ErrorCode code;

    DBCAllocator* a = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();
    DBCSocketDomain dbcDomain = ctx ? ctx->domain : DBC_SOCK_IPV4;
    DBCSocketProto dbcProto = ctx ? ctx->protocol : DBC_PROTO_TCP;
    bool nonBlocking = ctx ? ctx->nonBlocking : false;
    bool useSSL = ctx ? ctx->useSSL : false;
    bool resuseAddr = ctx ? ctx->resuseAddr : false;

    int unixDomain;
    int unixType;

    switch(dbcDomain) {
        case DBC_SOCK_IPV4: unixDomain = AF_INET; break;
        case DBC_SOCK_IPV6: unixDomain = AF_INET6; break;
        case DBC_SOCK_UNIX: unixDomain = AF_UNIX; break;
        default:
            return (DBCOptSocket){ .code = ERR_ILLEGAL_PARAMS };
    }

    switch (dbcProto) {
        case DBC_PROTO_TCP: unixType = SOCK_STREAM; break;
        case DBC_PROTO_UDP: unixType = SOCK_DGRAM; break;
        case DBC_PROTO_QUIC:
            return (DBCOptSocket){ .code = ERR_NOT_IMPLEMENTED };
        default:
            return (DBCOptSocket){ .code = ERR_ILLEGAL_PARAMS };
    }

    struct sockaddr_in serv_addr = {0};
    serv_addr.sin_family = unixDomain;
    serv_addr.sin_port = htons(port);

    if (interface == NULL) {
        serv_addr.sin_addr.s_addr = INADDR_ANY;
    }
    else if (inet_pton(unixDomain, interface, &serv_addr.sin_addr) < 0) {
        return (DBCOptSocket){ .code = ERR_PARSE_FAIL };
    }

    int extraFlags = 0;

    if (nonBlocking) {
        extraFlags |= SOCK_NONBLOCK;
    }

    int sock = socket(unixDomain, unixType | extraFlags, 0);
    if (sock == -1) {
        return (DBCOptSocket){ .code = ERR_SYSCALL_FAIL };
    }

    #ifndef SO_REUSEPORT
    #define SO_REUSEPORT 0
    #endif

    int opt = 1;
    if (resuseAddr && setsockopt(sock, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt))) {
        DBC_WARN("Failed to set reuseAddr on socket");
    }

    if (bind(sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        DBC_ERROR("Failed to bind socket");
        close(sock);
        return (DBCOptSocket){ .code = ERR_SYSCALL_FAIL };
    }

    if (listen(sock, 100) < 0) {
        DBC_ERROR("Failed to listen on socket");
        close(sock);
        return (DBCOptSocket){ .code = ERR_SYSCALL_FAIL };
    }

    DBCLinuxSocket* linuxSock = dbc_alloc(a, sizeof(DBCLinuxSocket));

    if (!linuxSock) {
        close(sock);
        return (DBCOptSocket){ .code = ERR_ALLOC_FAIL };
    }

    memset(linuxSock, 0, sizeof(*linuxSock));
    
    linuxSock->fd = sock;
    linuxSock->domain = dbcDomain;
    linuxSock->proto = dbcProto;
    linuxSock->sockType = DBC_SOCK_LISTEN;

    return (DBCOptSocket){
        .valid = true,
        .data.pointer = linuxSock,
        .read = __dbc_serverSocketRead,
        .write = __dbc_serverSocketWrite,
        .isOpen = __dbc_serverSocketIsOpen,
        .close = __dbc_serverSocketClose
    };
}

DBCOptSocket dbc_socketAccept(DBCOptSocket* listeningSocket) {
    PARAM_CHECK(listeningSocket, return (DBCOptSocket){ .code = ERR_ILLEGAL_PARAMS }; )
    if (!listeningSocket->valid) { return (DBCOptSocket){ .code = ERR_OPT_INVALID }; }

    DBCLinuxSocket* s = listeningSocket->data.pointer;

    struct sockaddr cli_addr;
    socklen_t cli_len = sizeof(cli_addr);
    int newSock = accept(s->fd, &cli_addr, &cli_len);

    if (newSock == -1) {
        return (DBCOptSocket){ .code = ERR_SYSCALL_FAIL };
    }

    DBCLinuxSocket* newLinSock = dbc_alloc(s->allocator, sizeof(*s));

    if (!newLinSock) {
        close(newSock);
        return (DBCOptSocket){ .code = ERR_ALLOC_FAIL };
    }

    memset(newLinSock, 0, sizeof(*newLinSock));

    newLinSock->fd = newSock;
    newLinSock->sockType = DBC_SOCK_SPAWNED;

    if (s->ssl) {
        if (!(newLinSock->ssl = SSL_new(sslCTX))) {
            close(newSock);
            dbc_free(newLinSock->allocator, newLinSock);
            return (DBCOptSocket){ .code = ERR_LIBRARY_CALL_FAIL };
        }
    }

    return (DBCOptSocket){
        .valid = true,
        .data.pointer = newLinSock,
        .read = __dbc_socketRead,
        .write = __dbc_socketWrite,
        .isOpen = __dbc_socketIsOpen,
        .close = __dbc_socketClose
    };
}

DBCOptSocket dbc_socketConnect(const char* address, uint16_t port, DBCSocketContext* nullable ctx) {
    ErrorCode code;

    DBCAllocator* a = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();
    DBCSocketDomain dbcDomain = ctx ? ctx->domain : DBC_SOCK_IPV4;
    DBCSocketProto dbcProto = ctx ? ctx->protocol : DBC_PROTO_TCP;
    bool nonBlocking = ctx ? ctx->nonBlocking : false;
    bool useSSL = ctx ? ctx->useSSL : false;

    if (ctx && !useSSL) {
        DBC_INFO("Heads up, you specified a client socket that doesn't use SSL, in case that wasn't intended");
    }

    if (useSSL && !dbc_libIsLoadedOpenSSL()) {
        if ((code = __dbc_loadOpenssl())) {
            DBC_WARN("Failed to load libssl.so, can't create SSL encrypted sockets");
        }
    }

    int unixDomain;
    int unixType;

    switch(dbcDomain) {
        case DBC_SOCK_IPV4: unixDomain = AF_INET; break;
        case DBC_SOCK_IPV6: unixDomain = AF_INET6; break;
        case DBC_SOCK_UNIX: unixDomain = AF_UNIX; break;
        default:
            return (DBCOptSocket){ .code = ERR_ILLEGAL_PARAMS };
    }

    switch (dbcProto) {
        case DBC_PROTO_TCP: unixType = SOCK_STREAM; break;
        case DBC_PROTO_UDP: unixType = SOCK_DGRAM; break;
        case DBC_PROTO_QUIC:
            return (DBCOptSocket){ .code = ERR_NOT_IMPLEMENTED };
        default:
            return (DBCOptSocket){ .code = ERR_ILLEGAL_PARAMS };
    }


    #if 0 
    struct sockaddr_in serv_addr = {0};
    serv_addr.sin_family = unixDomain;
    serv_addr.sin_port = htons(port);

    if (inet_pton(unixDomain, address, &serv_addr.sin_addr) < 0) {
        return (DBCOptSocket){ .code = ERR_PARSE_FAIL };
    }

    int extraFlags = 0;

    if (nonBlocking) {
        extraFlags |= SOCK_NONBLOCK;
    }

    int sock = socket(unixDomain, unixType | extraFlags, 0);
    if (sock == -1) {
        return (DBCOptSocket){ .code = ERR_SYSCALL_FAIL };
    }

    if (connect(sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        close(sock);
        int64_t e = errno;
        DBC_VERBOSE("Errno on connect fail: {int64_t}", e);
        return (DBCOptSocket){ .code = ERR_SYSCALL_FAIL };
    }
    #else
    struct addrinfo hints = {0};
    struct addrinfo* res;

    switch(dbcDomain) {
        case DBC_SOCK_IPV4: hints.ai_family = AF_INET; break;
        case DBC_SOCK_IPV6: hints.ai_family = AF_INET6; break;
        default: hints.ai_family = AF_UNSPEC; break;
    }

    hints.ai_socktype = dbcProto == DBC_PROTO_TCP ? SOCK_STREAM : SOCK_DGRAM;

    char portStr[10];
    size_t portStrLen = dbc_format(portStr, sizeof(portStr) - 1, "{uint16_t}", port);
    portStr[portStrLen] = '\0';

    int gaiResult = getaddrinfo(address, portStr, &hints, &res);
    if (gaiResult < 0) {
        return (DBCOptSocket){ .code = ERR_PARSE_FAIL };
    }

    int sock = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (sock == -1) {
        freeaddrinfo(res);
        return (DBCOptSocket){ .code = ERR_SYSCALL_FAIL };
    }

    int connRes = connect(sock, res->ai_addr, res->ai_addrlen);
    if (connRes < 0) {
        close(sock);
        freeaddrinfo(res);
        return (DBCOptSocket){ .code = ERR_SYSCALL_FAIL };
    }

    freeaddrinfo(res);
    #endif

    DBCLinuxSocket* linuxSock = dbc_alloc(a, sizeof(DBCLinuxSocket));

    if (!linuxSock) {
        close(sock);
        return (DBCOptSocket){ .code = ERR_ALLOC_FAIL };
    }

    memset(linuxSock, 0, sizeof(*linuxSock));

    linuxSock->allocator = a;
    linuxSock->fd = sock;
    linuxSock->domain = dbcDomain;
    linuxSock->proto = dbcProto;
    linuxSock->sockType = DBC_SOCK_CONNECTED;

    if (useSSL) {
        linuxSock->ssl = SSL_new(sslCTX);
        if (!linuxSock->ssl) {
            DBC_ERROR("SSL creation failed"); 
            close(sock);
            dbc_free(a, linuxSock);
            return (DBCOptSocket){ .code = ERR_LIBRARY_CALL_FAIL };
        }

        SSL_set_fd(linuxSock->ssl, linuxSock->fd);
        SSL_ctrl(linuxSock->ssl, SSL_CTRL_SET_TLSEXT_HOSTNAME, TLSEXT_NAMETYPE_host_name, (void*)address);

        if (SSL_connect(linuxSock->ssl) != 1) {
            char errbuf[512];
            memset(errbuf, 0, sizeof(errbuf));
            unsigned long err = ERR_get_error();
            ERR_error_string_n(err, errbuf, sizeof(errbuf) - 1);

            DBC_ERROR("SSL connection failed: {char*}", errbuf);
            close(sock);
            dbc_free(a, linuxSock);
            return (DBCOptSocket){ .code = ERR_LIBRARY_CALL_FAIL };
        }
    }

    return (DBCOptSocket){
        .valid = true,
        .code = ERR_SUCCESS,
        .data.pointer = linuxSock,
        .read = __dbc_socketRead,
        .write = __dbc_socketWrite,
        .isOpen = __dbc_socketIsOpen,
        .close = __dbc_socketClose
    };
}

void dbc_socketClose(DBCOptSocket* socket) {
    PARAM_CHECK(socket && socket->valid, return; );
    socket->close(socket);
}

DBCOptNumber dbc_socketRead(DBCOptSocket* socket, void* buf, size_t maxRead) {
    PARAM_CHECK(socket && buf && maxRead > 0, return (DBCOptNumber){ .code = ERR_ILLEGAL_PARAMS }; );
    
    return socket->read(socket, buf, maxRead);
}

DBCOptNumber dbc_socketWrite(DBCOptSocket* socket, const void* buf, size_t maxWrite) {
    PARAM_CHECK(socket && buf && maxWrite > 0, return (DBCOptNumber){ .code = ERR_ILLEGAL_PARAMS }; );

    return socket->write(socket, buf, maxWrite);
}