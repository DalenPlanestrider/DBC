#ifndef DBC_HTTP_H
#define DBC_HTTP_H

#include "dbc/core/string.h"

CPPGUARD

typedef struct {
    str** keys;
    str** values;
    size_t count;
    size_t cap;
} DBCHTTPHeader;

typedef enum {
    DBC_HTTP_DEFAULT,
    DBC_HTTP_1_0,
    DBC_HTTP_1_1,
    DBC_HTTP_2_0,
    DBC_HTTP_3_0
} DBCHTTPVersion;

typedef enum {
    DBC_HTTP_GET,
    DBC_HTTP_HEAD,
    DBC_HTTP_POST,
    DBC_HTTP_PUT,
    DBC_HTTP_DELETE,
    DBC_HTTP_CONNECT,
    DBC_HTTP_OPTIONS,
    DBC_HTTP_TRACE,
    DBC_HTTP_PATCH
} DBCHTTPMethod;

#define DBC_URL_MAX_PROTOCOL 255
#define DBC_URL_MAX_HOSTNAME 255
#define DBC_URL_MAX_PATH 8191

typedef struct {
    bool valid;
    ErrorCode code;
    size_t errorLoc;
    uint16_t port;
    char protocol[DBC_URL_MAX_PROTOCOL + 1];
    char hostname[DBC_URL_MAX_HOSTNAME + 1];
    char path[DBC_URL_MAX_PATH + 1];
} DBCOptURLParse;

DBCOptURLParse dbc_urlParse(const char* url);

typedef struct {
    DBCAllocator* alloc;
    DBCHTTPHeader header;
    DBCHTTPVersion version;
    DBCHTTPMethod method;
    str* body;
} DBCHTTPRequest;

typedef struct {
    bool valid;
    ErrorCode code;
    DBCHTTPRequest* request;
} DBCOptHTTPRequest;


DBCOptHTTPRequest dbc_httpRequestInit(DBCAllocator* nullable alloc);
ErrorCode dbc_httpRequestSetHeader(DBCHTTPRequest* request, const char* key, const char* value);
void dbc_httpRequestSetBody(DBCHTTPRequest* request, const char* body);
void dbc_httpRequestDeinit(DBCHTTPRequest* request);


typedef struct {
    DBCAllocator* alloc;
    DBCHTTPHeader header;
    DBCHTTPVersion version;
    int code;
    str* body;
} DBCHTTPResponse;

typedef struct {
    bool valid;
    ErrorCode code;
    DBCHTTPResponse* response;
} DBCOptHTTPResponse;

typedef struct {
    bool valid;
    ErrorCode code;
    size_t errorLoc;
    DBCHTTPResponse* response;
} DBCOptHTTPParse;

void dbc_httpResponseDeinit(DBCHTTPResponse* response);
DBCOptHTTPParse dbc_httpResponseParse(DBCAllocator* nullable alloc, strview content);


DBCOptHTTPResponse dbc_httpDispatchOnce(const char* url, DBCHTTPRequest* request);

CPPEND

#endif //DBC_HTTP_H