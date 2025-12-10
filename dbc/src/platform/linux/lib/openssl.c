#include "dbc/platform/linux/lib/openssl.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"

#if DBC_LIBRARY_OPENSSL_STATIC

ErrorCode dbc_libLoadOpenSSL(void) { return ERR_SUCCESS; }
void dbc_libUnloadOpenSSL(void) { /* NO OP */ }
bool dbc_libIsLoadedOpenSSL(void) { return true; }
bool dbc_libIsAvailableOpenSSL(void) { return true; }

#elif DBC_LIBRARY_OPENSSL_PRESENT

static DBCLibrary libOpenSSL;
static bool isLoaded = false;

static DBCLoaderFunc loader = dbc_librarySymbol;
#define load(name, namestr) if ((code = loader(libOpenSSL, namestr, (void**)&__dbc_##name))) { goto fail; }
PFN_OPENSSL_init_ssl __dbc_OPENSSL_init_ssl = NULL;
PFN_OPENSSL_init_crypto __dbc_OPENSSL_init_crypto = NULL;
PFN_SSL_CTX_new __dbc_SSL_CTX_new = NULL;
PFN_SSL_CTX_free __dbc_SSL_CTX_free = NULL;
PFN_SSL_CTX_ctrl __dbc_SSL_CTX_ctrl = NULL;
PFN_SSL_CTX_set_cipher_list __dbc_SSL_CTX_set_cipher_list = NULL;
PFN_SSL_new __dbc_SSL_new = NULL;
PFN_SSL_set_fd __dbc_SSL_set_fd = NULL;
PFN_SSL_connect __dbc_SSL_connect = NULL;
PFN_SSL_shutdown __dbc_SSL_shutdown = NULL;
PFN_SSL_free __dbc_SSL_free = NULL;
PFN_SSL_read __dbc_SSL_read = NULL;
PFN_SSL_write __dbc_SSL_write = NULL;
PFN_SSL_ctrl __dbc_SSL_ctrl = NULL;
PFN_ERR_error_string_n __dbc_ERR_error_string_n = NULL;
PFN_ERR_get_error __dbc_ERR_get_error = NULL;
PFN_TLS_client_method __dbc_TLS_client_method = NULL;


static ErrorCode loadBlock0(void) {
    ErrorCode code = ERR_SUCCESS;
    load(OPENSSL_init_ssl, "OPENSSL_init_ssl")
    load(OPENSSL_init_crypto, "OPENSSL_init_crypto")
    load(SSL_CTX_new, "SSL_CTX_new")
    load(SSL_CTX_free, "SSL_CTX_free")
    load(SSL_CTX_ctrl, "SSL_CTX_ctrl")
    load(SSL_CTX_set_cipher_list, "SSL_CTX_set_cipher_list")
    load(SSL_new, "SSL_new")
    load(SSL_set_fd, "SSL_set_fd")
    load(SSL_connect, "SSL_connect")
    load(SSL_shutdown, "SSL_shutdown")
    load(SSL_free, "SSL_free")
    load(SSL_read, "SSL_read")
    load(SSL_write, "SSL_write")
    load(SSL_ctrl, "SSL_ctrl")
    load(ERR_error_string_n, "ERR_error_string_n")
    load(ERR_get_error, "ERR_get_error")
    load(TLS_client_method, "TLS_client_method")

fail:
    return code;
}

ErrorCode dbc_libLoadOpenSSL(void) {
    if (isLoaded) { return ERR_SUCCESS; }

    ErrorCode code = ERR_SUCCESS;
    strbuf path = dbc_strbufStack(4096);

    try(dbc_libraryLocate("libssl.so", &path)) {
        goto end;
    }

    try(dbc_libraryOpen(dbc_strviewFrom(&path), NULL, &libOpenSSL)) {
        goto end;
    }

    try(loadBlock0()) { goto end; }

end:
    if (code) {
        DBC_TRACE("Loader reports that OpenSSL failed to load: {code}", code);
        dbc_libraryClose(libOpenSSL);
        libOpenSSL = NULL;
        return code;
    }

    isLoaded = true;
    return code;
}

void dbc_libUnloadOpenSSL(void) {
    if (isLoaded) {
        dbc_libraryClose(libOpenSSL);
        isLoaded = false;
        libOpenSSL = NULL;
    }
}

bool dbc_libIsLoadedOpenSSL(void) { return isLoaded; }

bool dbc_libIsAvailableOpenSSL(void) {
    strbuf path = dbc_strbufStack(4096);

    ErrorCode code;
    try(dbc_libraryLocate("libssl.so", &path)) { return false; }

    return true;
}

#else

ErrorCode dbc_libLoadOpenSSL(void) { return ERR_COMPILED_WITHOUT_SUPPORT; }
void dbc_libUnloadOpenSSL(void) { /* NO OP */ }
bool dbc_libIsLoadedOpenSSL(void) { return false; }
bool dbc_libIsAvailableOpenSSL(void) { return false; }

#endif