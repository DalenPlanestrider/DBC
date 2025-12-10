#ifndef DBC_LIB_OPENSSL_H
#define DBC_LIB_OPENSSL_H

#include "dbc/core/core.h"
#include "dbc/system/file.h"

#if DBC_LIBRARY_OPENSSL_PRESENT
//block 0
#include <openssl/ssl.h>
#include <openssl/err.h>

#if !DBC_LIBRARY_OPENSSL_STATIC
typedef int (*PFN_OPENSSL_init_ssl)(uint64_t opts, const OPENSSL_INIT_SETTINGS* settings);
typedef int (*PFN_OPENSSL_init_crypto)(uint64_t opts, const OPENSSL_INIT_SETTINGS* settings);
typedef SSL_CTX* (*PFN_SSL_CTX_new)(const SSL_METHOD* method);
typedef void (*PFN_SSL_CTX_free)(SSL_CTX* ctx);
typedef long (*PFN_SSL_CTX_ctrl)(SSL_CTX* ctx, int cmd, long larg, void* parg);
typedef int (*PFN_SSL_CTX_set_cipher_list)(SSL_CTX* ctx, const char* str);
typedef SSL* (*PFN_SSL_new)(SSL_CTX* ctx);
typedef int (*PFN_SSL_set_fd)(SSL* ssl, int fd);
typedef int (*PFN_SSL_connect)(SSL* ssl);
typedef int (*PFN_SSL_shutdown)(SSL* ssl);
typedef void (*PFN_SSL_free)(SSL* ssl);
typedef int (*PFN_SSL_read)(SSL* ssl, void* buf, int num);
typedef int (*PFN_SSL_write)(SSL* ssl, const void* buf, int num);
typedef long (*PFN_SSL_ctrl)(SSL* ssl, int cmd, long larg, void* parg);
typedef char* (*PFN_ERR_error_string_n)(unsigned long e, char* buf, size_t len);
typedef unsigned long (*PFN_ERR_get_error)();
typedef const SSL_METHOD* (*PFN_TLS_client_method)();

extern PFN_OPENSSL_init_ssl __dbc_OPENSSL_init_ssl;
extern PFN_OPENSSL_init_crypto __dbc_OPENSSL_init_crypto;
extern PFN_SSL_CTX_new __dbc_SSL_CTX_new;
extern PFN_SSL_CTX_free __dbc_SSL_CTX_free;
extern PFN_SSL_CTX_ctrl __dbc_SSL_CTX_ctrl;
extern PFN_SSL_CTX_set_cipher_list __dbc_SSL_CTX_set_cipher_list;
extern PFN_SSL_new __dbc_SSL_new;
extern PFN_SSL_set_fd __dbc_SSL_set_fd;
extern PFN_SSL_connect __dbc_SSL_connect;
extern PFN_SSL_shutdown __dbc_SSL_shutdown;
extern PFN_SSL_free __dbc_SSL_free;
extern PFN_SSL_read __dbc_SSL_read;
extern PFN_SSL_write __dbc_SSL_write;
extern PFN_SSL_ctrl __dbc_SSL_ctrl;
extern PFN_ERR_error_string_n __dbc_ERR_error_string_n;
extern PFN_ERR_get_error __dbc_ERR_get_error;
extern PFN_TLS_client_method __dbc_TLS_client_method;

#define OPENSSL_init_ssl(opts, settings) __dbc_OPENSSL_init_ssl(opts, settings)
#define OPENSSL_init_crypto(opts, settings) __dbc_OPENSSL_init_crypto(opts, settings)
#define SSL_CTX_new(method) __dbc_SSL_CTX_new(method)
#define SSL_CTX_free(ctx) __dbc_SSL_CTX_free(ctx)
#define SSL_CTX_ctrl(ctx, cmd, larg, parg) __dbc_SSL_CTX_ctrl(ctx, cmd, larg, parg)
#define SSL_CTX_set_cipher_list(ctx, str) __dbc_SSL_CTX_set_cipher_list(ctx, str)
#define SSL_new(ctx) __dbc_SSL_new(ctx)
#define SSL_set_fd(ssl, fd) __dbc_SSL_set_fd(ssl, fd)
#define SSL_connect(ssl) __dbc_SSL_connect(ssl)
#define SSL_shutdown(ssl) __dbc_SSL_shutdown(ssl)
#define SSL_free(ssl) __dbc_SSL_free(ssl)
#define SSL_read(ssl, buf, num) __dbc_SSL_read(ssl, buf, num)
#define SSL_write(ssl, buf, num) __dbc_SSL_write(ssl, buf, num)
#define SSL_ctrl(ssl, cmd, larg, parg) __dbc_SSL_ctrl(ssl, cmd, larg, parg)
#define ERR_error_string_n(e, buf, len) __dbc_ERR_error_string_n(e, buf, len)
#define ERR_get_error() __dbc_ERR_get_error()
#define TLS_client_method() __dbc_TLS_client_method()

#endif //DBC_LIBRARY_OPENSSL_STATIC
//end block 0

#endif //DBC_LIBRARY_OPENSSL_PRESENT

ErrorCode dbc_libLoadOpenSSL(void);
void dbc_libUnloadOpenSSL(void);
bool dbc_libIsLoadedOpenSSL(void);
bool dbc_libIsAvailableOpenSSL(void);
DBCLibrary* dbc_libGetRawOpenSSL(void);

#endif //DBC_LIBRARY_OPENSSL_H