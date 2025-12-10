#include "dbc/experimental/http.h"
#include "dbc/core/string.h"
#include "dbc/core/log.h"
#include "dbc/math/math.h"
#include "dbc/system/network.h"

DBCOptURLParse dbc_urlParse(const char* url) {
    DBCOptURLParse result = {0};

    strbuf buf = dbc_strbufStack(8192);
    strview view = dbc_strviewFromC(url);

    const char* dataStart = view.data;

    if (dbc_strviewContains(&view, "://")) {
        dbc_strviewShiftUntil(&view, &buf, "://");

        if (dbc_strequalStrbufToC(&buf, "http")) {
            result.port = 80;
        }
        else if (dbc_strequalStrbufToC(&buf, "https")) {
            result.port = 443;
        }
        else {
            DBC_WARN("Unknown protocol, don't know port: {char*}", buf.data);
        }

        memcpy(result.protocol, buf.data, MIN(DBC_URL_MAX_PROTOCOL, dbc_strlenStrbuf(&buf)));
        dbc_strbufClear(&buf);
        dbc_strviewPopChars(&view, 3);
    }
    else {
        DBC_VERBOSE("URL has no protocol, assuming HTTPS");
        memcpy(result.protocol, "https", MIN(DBC_URL_MAX_PROTOCOL, 5));
        result.port = 443;
    }

    while(view.data[0] != ':' && view.data[0] != '/' && view.len > 0) {
        dbc_strbufAppendChar(&buf, dbc_strviewPopChar(&view));
    }

    memcpy(result.hostname, buf.data, MIN(DBC_URL_MAX_HOSTNAME, dbc_strlenStrbuf(&buf)));
    dbc_strbufClear(&buf);

    if (view.len == 0) {
        result.path[0] = '/';
        result.valid = true;
        return result;
    }

    if (view.data[0] == ':') {
        dbc_strviewPopChar(&view);

        const char* numStart = view.data;

        while(dbc_isNumber(view.data[0])) {
            dbc_strbufAppendChar(&buf, dbc_strviewPopChar(&view));
        }

        DBCOptNumberParse oparse = dbc_strToU64(dbc_strviewFromStrbuf(&buf));
        if (!oparse.valid) {
            return (DBCOptURLParse){
                .code = oparse.code,
                .errorLoc = (numStart - dataStart) + oparse.errorLoc
            };
        }

        if (oparse.value.u64 > UINT16_MAX) {
            return (DBCOptURLParse){
                .code = ERR_NUMERIC_OVERFLOW,
                .errorLoc = (numStart - dataStart)
            };
        }

        result.port = (uint16_t)oparse.value.u64;
    }

    if (view.len == 0) {
        result.path[0] = '/';
        result.valid = true;
        return result;
    }
    else if (view.data[0] == '/') {
        //TODO: do a better check than this, check for illegal characters and such
        memcpy(result.path, view.data, MIN(DBC_URL_MAX_PATH, view.len));
    }
    else {
        return (DBCOptURLParse){
            .code = ERR_PARSE_FAIL,
            .errorLoc = (view.data - dataStart)
        };
    }

    result.valid = true;
    return result;
}


DBCOptHTTPRequest dbc_httpRequestInit(DBCAllocator* nullable alloc) {
    DBCAllocator* a = alloc ? alloc : dbc_globalAllocator();
    
    DBCHTTPRequest* p = dbc_alloc(a, sizeof(DBCHTTPRequest));
    if (!p) { return (DBCOptHTTPRequest){ .code = ERR_ALLOC_FAIL }; }

    memset(p, 0, sizeof(*p));
    p->alloc = a;
    return (DBCOptHTTPRequest){
        .valid = true,
        .request = p
    };
}

ErrorCode dbc_httpRequestSetHeader(DBCHTTPRequest* request, const char* key, const char* value) {
    PARAM_CHECK(request && request->alloc && key && value && key[0] != '\0', return ERR_ILLEGAL_PARAMS; )

    for(size_t i = 0; i < request->header.count; i++) {
        if (dbc_strequalStrToC(request->header.keys[i], key)) {
            dbc_free(request->alloc, request->header.values[i]);

            request->header.values[i] = dbc_strdupC(request->alloc, value);
            if (!request->header.values[i]) { return ERR_ALLOC_FAIL; }

            return ERR_SUCCESS;
        }
    }

    if (request->header.count >= request->header.cap) {
        size_t targetSize = request->header.cap == 0 ? 10 : request->header.cap * 2;
        request->header.keys = dbc_allocOrResize(request->alloc, request->header.keys, request->header.count * sizeof(str*), targetSize * sizeof(str*));
        if(!request->header.keys) { return ERR_ALLOC_FAIL; }

        request->header.values = dbc_allocOrResize(request->alloc, request->header.values, request->header.count * sizeof(str*), targetSize * sizeof(str*));
        if(!request->header.values) { return ERR_ALLOC_FAIL; }
    }

    request->header.keys[request->header.count] = dbc_strdupC(request->alloc, key);
    if (!request->header.keys[request->header.count]) { return ERR_ALLOC_FAIL; }

    request->header.values[request->header.count] = dbc_strdupC(request->alloc, value);
    if (!request->header.values[request->header.count]) { return ERR_ALLOC_FAIL; }

    request->header.count++;

    return ERR_SUCCESS;
}

void dbc_httpRequestSetBody(DBCHTTPRequest* request, const char* body) {
    if (request->body) {
        dbc_free(request->alloc, request->body);
    }

    request->body = dbc_strdupC(request->alloc, body);
}

void dbc_httpRequestDeinit(DBCHTTPRequest* request) {
    if (!request || !request->alloc) { return; }

    dbc_free(request->alloc, request->body);

    for(size_t i = 0; i < request->header.count; i++) {
        dbc_free(request->alloc, request->header.keys[i]);
        dbc_free(request->alloc, request->header.values[i]);
    }

    dbc_free(request->alloc, request);
}

void dbc_httpResponseDeinit(DBCHTTPResponse* response) {
    if (!response || !response->alloc) { return; }

    
    dbc_free(response->alloc, response->body);

    for(size_t i = 0; i < response->header.count; i++) {
        dbc_free(response->alloc, response->header.keys[i]);
        dbc_free(response->alloc, response->header.values[i]);
    }

    dbc_free(response->alloc, response);
}

DBCOptHTTPParse dbc_httpResponseParse(DBCAllocator* nullable alloc, strview content) {
    return (DBCOptHTTPParse){
        .code = ERR_NOT_IMPLEMENTED
    };
}


DBCOptHTTPResponse dbc_httpDispatchOnce(const char* url, DBCHTTPRequest* request) {
    DBCOptURLParse urlParse = dbc_urlParse(url);

    if (!urlParse.valid) {
        return (DBCOptHTTPResponse){
            .code = urlParse.code,
        };
    }

    strbuf buffer = dbc_strbufInit(request->alloc);

    switch(request->method) {
        case DBC_HTTP_GET: dbc_strbufAppendCstr(&buffer, "GET "); break;
        case DBC_HTTP_HEAD: dbc_strbufAppendCstr(&buffer, "HEAD "); break;
        case DBC_HTTP_POST: dbc_strbufAppendCstr(&buffer, "POST "); break;
        case DBC_HTTP_PUT: dbc_strbufAppendCstr(&buffer, "PUT "); break;
        case DBC_HTTP_DELETE: dbc_strbufAppendCstr(&buffer, "DELETE "); break;
        case DBC_HTTP_CONNECT: dbc_strbufAppendCstr(&buffer, "CONNECT "); break;
        case DBC_HTTP_OPTIONS: dbc_strbufAppendCstr(&buffer, "OPTIONS "); break;
        case DBC_HTTP_TRACE: dbc_strbufAppendCstr(&buffer, "TRACE "); break;
        case DBC_HTTP_PATCH: dbc_strbufAppendCstr(&buffer, "PATCH "); break;
        default:
            dbc_strbufDeinit(&buffer);
            return (DBCOptHTTPResponse){
                .code = ERR_ILLEGAL_PARAMS
            };
    }

    dbc_strbufAppendCstr(&buffer, urlParse.path);
    dbc_strbufAppendChar(&buffer, ' ');

    switch(request->version) {
        case DBC_HTTP_1_0: dbc_strbufAppendCstr(&buffer, "HTTP/1.0\r\n"); break;
        case DBC_HTTP_DEFAULT:
        case DBC_HTTP_1_1: dbc_strbufAppendCstr(&buffer, "HTTP/1.1\r\n"); break;
        case DBC_HTTP_2_0: dbc_strbufAppendCstr(&buffer, "HTTP/2.0\r\n"); break;
        case DBC_HTTP_3_0: dbc_strbufAppendCstr(&buffer, "HTTP/3.0\r\n"); break;
        default:
            dbc_strbufDeinit(&buffer);
            return (DBCOptHTTPResponse){
                .code = ERR_ILLEGAL_PARAMS
            };
    }

    dbc_strbufAppendCstr(&buffer, "Host: ");
    dbc_strbufAppendCstr(&buffer, urlParse.hostname);
    dbc_strbufAppendCstr(&buffer, "\r\n");

    
    for(size_t i = 0; i < request->header.count; i++) {
        dbc_strbufAppendStrPtr(&buffer, request->header.keys[i]);
        dbc_strbufAppendCstr(&buffer, ": ");
        dbc_strbufAppendStrPtr(&buffer, request->header.values[i]);
        dbc_strbufAppendCstr(&buffer, "\r\n");
    }

    dbc_strbufAppendCstr(&buffer, "Content-Length: ");

    char chunk[512];
    size_t numLen = dbc_format(chunk, sizeof(chunk) - 1, "{size_t}", request->body ? request->body->len : 0);
    chunk[numLen] = '\0';
    dbc_strbufAppendCstr(&buffer, chunk);
    dbc_strbufAppendCstr(&buffer, "\r\n\r\n");

    DBCSocketContext sockCTX = {
        .useSSL = dbc_strequalCToC(urlParse.protocol, "https")
    };

    DBCOptSocket socket = dbc_socketConnect(urlParse.hostname, urlParse.port, &sockCTX);
    if (!socket.valid) {
        dbc_socketClose(&socket);
        return (DBCOptHTTPResponse){
            .code = socket.code
        };
    }

    dbc_socketWrite(&socket, buffer.data, dbc_strlenStrbuf(&buffer));
    dbc_strbufClear(&buffer);

    size_t total = request->body ? request->body->len : 0;
    size_t pos = 0;
    
    while(total > 0) {
        DBCOptNumber written = dbc_socketWrite(&socket, request->body->data + pos, total);

        if (!written.valid) {
            dbc_socketClose(&socket);
            dbc_strbufDeinit(&buffer);
            return (DBCOptHTTPResponse){
                .code = written.code 
            };
        }

        total -= written.val.size;
        pos += written.val.size;
    }


    size_t totalRead = 0;
    size_t contentSize = 0;
    ssize_t headerTermLoc = -1;
    size_t totalToRead = SIZE_MAX;

    while(totalRead < totalToRead) {
        DBCOptNumber read = dbc_socketRead(&socket, chunk, sizeof(chunk) - 1);
        if (!read.valid) {
            dbc_socketClose(&socket);
            dbc_strbufDeinit(&buffer);
            return (DBCOptHTTPResponse){
                .code = read.code 
            };
        }

        chunk[read.val.size] = '\0';
        dbc_strbufAppendCstr(&buffer, chunk);

        totalRead += read.val.size;

        if (headerTermLoc == -1) {
            headerTermLoc = dbc_strbufFind(&buffer, "\r\n\r\n");

            if (headerTermLoc != -1) {
                ssize_t contentSizePos = dbc_strbufFind(&buffer, "Content-Length: ");
                if (contentSizePos == -1) {
                    dbc_socketClose(&socket);
                    dbc_strbufDeinit(&buffer);
                    return (DBCOptHTTPResponse){
                        .code = ERR_INVALID_STATE
                    };
                }

                strview view = dbc_strviewFromStrbuf(&buffer);
                dbc_strviewPopChars(&view, contentSizePos + 16);
                size_t numLen = 0;

                for (; numLen < view.len; numLen++) {
                    if (!dbc_isNumber(view.data[numLen])) { break; }
                }

                view.len = numLen;

                DBCOptNumberParse onum = dbc_strToU64(view);

                if (!onum.valid) {
                    dbc_socketClose(&socket);
                    dbc_strbufDeinit(&buffer);
                    return (DBCOptHTTPResponse){
                        .code = onum.code
                    };
                }

                contentSize = onum.value.u64;

                totalToRead = 
                    headerTermLoc + 4 + // headerTermLoc is how big the header is, +4 for the \r\n\r\n
                    contentSize;        // Plus the body size
            }
        }
    }

    dbc_socketClose(&socket);

    DBCOptHTTPParse oRespParse = dbc_httpResponseParse(request->alloc, dbc_strviewFromStrbuf(&buffer));

    dbc_strbufDeinit(&buffer);

    return (DBCOptHTTPResponse){
        .valid = oRespParse.valid,
        .code = oRespParse.code,
        .response = oRespParse.response
    };
}