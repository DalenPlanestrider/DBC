#define DBC_INTERNAL 1
#include "dbc/core/string.h"
#include "dbc/core/log.h"
#include "dbc/math/math.h"
#include "dbc/core/vector.h"



int dbc_memcmp(const void* m1, const void* m2, size_t len) {
    #if DBC_AVX512_BW
    return __dbc_vmemcmpAVX512(m1, m2, len);
    #elif DBC_AVX2
    return __dbc_vmemcmpAVX(m1, m2, len);
    #elif DBC_SSE
    return __dbc_vmemcmpSSE(m1, m2, len);
    #else
    const uint8_t* b1 = m1;
    const uint8_t* b2 = m2;

    for(size_t i = 0; i < len; i++) {
        if (b1[i] != b2[i]) { return b1[i] < b2[i] ? -1 : 1; }
    }

    return 0;
    #endif
}


















bool dbc_isWhitespace(char chara) {
    static const char characters[] = {
        ' ', '\t', '\r', '\n'
    };

    for(size_t i = 0; i < sizeof(characters) / sizeof(characters[0]); i++) {
        if (characters[i] == chara) { return true; }
    }

    return false;
}

bool dbc_isNumber(char character) {
    return character >= '0' && character <= '9';
}

bool dbc_isAlpha(char character) {
    return
        (character >= 'a' && character <= 'z') ||
        (character >= 'A' && character <= 'Z');
}

size_t dbc_escapeUnprintable(char chara, char output[8]) {
    switch(chara) {
        case '\a': output[0] = '\\'; output[1] = 'a'; return 2;
        case '\b': output[0] = '\\'; output[1] = 'b'; return 2;
        case '\f': output[0] = '\\'; output[1] = 'f'; return 2;
        case '\n': output[0] = '\\'; output[1] = 'n'; return 2;
        case '\r': output[0] = '\\'; output[1] = 'r'; return 2;
        case '\t': output[0] = '\\'; output[1] = 't'; return 2;
        case '\v': output[0] = '\\'; output[1] = 'v'; return 2;
        default: output[0] = chara; return 1;
    }
}

uint8_t dbc_hexDigitValue(char digit) {
    switch(digit) {
        case '0': return 0;
        case '1': return 1;
        case '2': return 2;
        case '3': return 3;
        case '4': return 4;
        case '5': return 5;
        case '6': return 6;
        case '7': return 7;
        case '8': return 8;
        case '9': return 9;
        case 'a':
        case 'A': return 10;
        case 'b':
        case 'B': return 11;
        case 'c':
        case 'C': return 12;
        case 'd':
        case 'D': return 13;
        case 'e':
        case 'E': return 14;
        case 'f':
        case 'F': return 15;
        default: return 0;
    }
}







// ###################
// ## STRVIEW FUNCS ##
// ###################


bool dbc_strviewEmpty(strview view) {
    return view.data == nullptr || view.data[0] == '\0' || view.len == 0;
}


char dbc_strviewPopChar(strview* view) {
    if (!view || !view->data || view->len == 0) { return '\0'; }

    char res = view->data[0];
    view->data++;
    view->len--;

    return res;
}

strview dbc_strviewPopUntilChar(strview* view, char delim) {
    if (!view) { return (strview){0}; }

    strview copy = *view;
    copy.len = 0;

    while(view->len > 0 && view->data[0] != delim) {
        view->len--;
        view->data++;
        copy.len++;
    }

    return copy;
}

char dbc_strviewAdvanceChar(strview* view) {
    if (!view) { return '\0'; }

    if (view->len > 0) {
        char x = view->data[0];
        view->data++;
        view->len--;
        return x;
    }

    return '\0';
}

void dbc_strviewAdvanceBy(strview* view, size_t amount) {
    if (!view) { return; }

    size_t toAdvance = MIN(view->len, amount);
    view->data += toAdvance;
    view->len -= toAdvance;
}

void dbc_strviewShiftUntil(strview* view, strbuf* buf, const char* delim) {
    if (!view || !buf || !delim) { return; }

    size_t delimLen = dbc_strlenC(delim);
    while(view->len > delimLen) {
        if (dbc_strnequalStrviewPtrToC(view, delim, delimLen)) {
            return;
        }
        else {
            dbc_strbufAppendChar(buf, dbc_strviewAdvanceChar(view));
        }
    }

    dbc_strbufAppendStrviewPtr(buf, view);
    dbc_strviewAdvanceToEnd(view);
}

bool dbc_strviewContains(strview* view, const char* needle) {
    if (!view || !needle) { return false; }

    size_t needleLen = dbc_strlenC(needle);
    if (view->len < needleLen) {
        return false;
    }
    else if (view->len == needleLen) {
        return dbc_strequalStrviewPtrToC(view, needle);
    }
    else {
        for(size_t i = 0; i <= view->len - needleLen; i++) {
            if (dbc_strnequalCToC(view->data + i, needle, needleLen)) {
                return true;
            }
        }
    }


    return false;
}

void dbc_strviewAdvanceToEnd(strview* view) {
    if (view) {
        view->data += view->len;
        view->len = 0;
    }
}

void dbc_strviewPopChars(strview* view, size_t count) {
    if (view && view->len > count) {
        view->len -= count;
    }
    else {
        dbc_strviewAdvanceToEnd(view);
    }
}

void dbc_strviewTruncate(strview* view, size_t len) {
    if (view) {
        view->len = MIN(view->len, len);
    }
}

DBCOptNumberParse dbc_strToU64(strview string) {
    //PARAM_CHECK(string, return (DBCOptNumberParse){ .code = ERR_ILLEGAL_PARAMS }; );

    uint64_t value = 0;
    uint64_t iter = 0;

    for(size_t i = 0; i < string.len; i++) {
        iter = value * 10;

        #if DBC_DEBUG
        if (string.data[i] < '0' || string.data[i] > '9') { return (DBCOptNumberParse){ .code = ERR_PARSE_FAIL, .errorLoc = i }; }

        if (iter < value) { return (DBCOptNumberParse){ .code = ERR_NUMERIC_OVERFLOW, .errorLoc = i}; }
        #endif

        value = iter + string.data[i] - '0';
    }

    return (DBCOptNumberParse){
        .valid = true,
        .type = DBC_NUMBER_U64,
        .value = {
            .u64 = value
        }
    };
}

DBCOptNumberParse dbc_strToI64(strview string) {
    int64_t value = 0;
    int64_t iter = 0;

    bool neg = string.data[0] == '-';

    for(size_t i = neg ? 1 : 0; i < string.len; i++) {
        iter = value * 10;
        
        #if DBC_DEBUG
        if (string.data[i] < '0' || string.data[i] > '9') { 
            return (DBCOptNumberParse){ .code = ERR_PARSE_FAIL, .errorLoc = i };
        }

        if (iter < value) { return (DBCOptNumberParse){ .code = ERR_NUMERIC_OVERFLOW, .errorLoc = i}; }
        #endif

        value = iter + string.data[i] - '0';
    }

    return (DBCOptNumberParse){
        .valid = true,
        .type = DBC_NUMBER_I64,
        .value = {
            .i64 = neg ? -value : value
        }
    };
}

// Decimal formats
// 1234.5678
// .5678

DBCOptNumberParse dbc_strToFloat(strview string) {
    float value = 0.0f;
    int sign = 1;
    size_t start = 0;

    if (string.data[0] == '-') {
        sign = -1;
        start = 1;
    }
    else if (string.data[0] == '+') {
        start = 1;
    }

    size_t decimalPos = string.len;
    for(size_t i = start; i < string.len; i++) {
        if (string.data[i] == '.') {
            if (decimalPos != string.len) {
                return (DBCOptNumberParse){ .code = ERR_PARSE_FAIL, .errorLoc = i };
            }

            decimalPos = i;
            continue;
        }

        if (string.data[i] < '0' || string.data[i] > '9') {
            return (DBCOptNumberParse){ .code = ERR_PARSE_FAIL, .errorLoc = i };
        }
    }

    for(size_t i = 0; i < decimalPos; i++) {
        value = value * 10 + (float)(string.data[i] - '0');
    }

    float place = 0.1f;
    for(size_t i = decimalPos + 1; i < string.len; i++) {
        value += (float)(string.data[i] - '0') * place;
        place *= 0.1f;
    }

    return (DBCOptNumberParse){
        .valid = true,
        .type = DBC_NUMBER_F32,
        .value = {
            .f32 = value
        }
    };
}

DBCOptNumberParse dbc_strToDouble(strview string) {
    double value = 0.0;
    int sign = 1;
    size_t start = 0;

    if (string.data[0] == '-') {
        sign = -1;
        start = 1;
    }
    else if (string.data[0] == '+') {
        start = 1;
    }

    size_t decimalPos = string.len;
    for(size_t i = start; i < string.len; i++) {
        if (string.data[i] == '.') {
            if (decimalPos != string.len) {
                return (DBCOptNumberParse){ .code = ERR_PARSE_FAIL, .errorLoc = i };
            }

            decimalPos = i;
            continue;
        }

        if (string.data[i] < '0' || string.data[i] > '9') {
            return (DBCOptNumberParse){ .code = ERR_PARSE_FAIL, .errorLoc = i };
        }
    }

    for(size_t i = 0; i < decimalPos; i++) {
        value = value * 10 + (string.data[i] - '0');
    }

    double place = 0.1;
    for(size_t i = decimalPos + 1; i < string.len; i++) {
        value += (string.data[i] - '0') * place;
        place *= 0.1;
    }

    return (DBCOptNumberParse){
        .valid = true,
        .type = DBC_NUMBER_F64,
        .value = {
            .f64 = value * sign
        }
    };

}

strbuf dbc_strbufInit(DBCAllocator* nullable alloc) {
    DBCAllocator* a = alloc ? alloc : dbc_globalAllocator();
    //DBC_ASSERT(dbc_notScratch(a), "It is illegal to pass the scratch allocator into functions")

    return (strbuf){
        .allocator = a,
    };
}

void dbc_strbufDeinit(strbuf* buf) {
    if (!buf || !buf->allocator) { return; }

    dbc_free(buf->allocator, buf->data);
    memset(buf, 0, sizeof(strbuf));
}

ErrorCode dbc_strbufReserve(strbuf* buf, size_t bytes) {
    PARAM_CHECK(buf && bytes > 0,
        return ERR_ILLEGAL_PARAMS;
    )

    if (buf->buflen >= bytes) { return ERR_SUCCESS; }
    if (!buf->allocator) { return ERR_NO_ALLOCATOR; }

    if (!buf->data) {
        char* newbuf = dbc_alloc(buf->allocator, bytes);
        if (!newbuf) { return ERR_ALLOC_FAIL; }

        buf->data = newbuf;
        buf->buflen = bytes;
        buf->bufavail = bytes;
    }
    else {
        size_t curUsed = dbc_strlenStrbuf(buf);
        size_t total = curUsed + bytes;

        char* newbuf = dbc_realloc(buf->allocator, buf->data, total);
        if (!newbuf) { return ERR_ALLOC_FAIL; }

        buf->data = newbuf;
        buf->buflen = total;
        buf->bufavail = bytes;
    }

    return ERR_SUCCESS;
}

void dbc_strbufClear(strbuf* buf) {
    if (!buf) { return; }
    
    buf->bufavail = buf->buflen;

    if (buf->data) {
        buf->data[0] = '\0';
    }
}

static inline bool dbc_strbufFits(const strbuf* buf, size_t datalen) {
    return buf->bufavail >= datalen + 1;
}

static inline void dbc_strbufAppendWhatCan(strbuf* buf, const char* data, size_t datalen) {
    size_t bufused = dbc_strlenStrbuf(buf);
    size_t realAvail = buf->bufavail == 0 ? 0 : buf->bufavail - 1; // -1 for null term

    const size_t toCopy = MIN(datalen, realAvail);
    memcpy(buf->data + bufused, data, toCopy);
    buf->bufavail -= realAvail;
}

ErrorCode dbc_strbufAppendChar(strbuf* buf, char chara) {
    size_t bufused = dbc_strlenStrbuf(buf);

    if (dbc_strbufFits(buf, 1)) {
        buf->data[bufused] = chara;
        buf->data[bufused + 1] = '\0';
        buf->bufavail--;
    }
    else if (buf->allocator) {
        if (buf->buflen == 0) {
            char* newbuf = dbc_alloc(buf->allocator, 512);
            if (!newbuf) { return ERR_ALLOC_FAIL; }

            memset(newbuf, 0, 512);

            buf->data = newbuf;
            buf->buflen = 512;
            buf->bufavail = 512;
        }
        else {
            char* newbuf = dbc_realloc(buf->allocator, buf->data, buf->buflen * 2);
            if (!newbuf) { return ERR_ALLOC_FAIL; }

            buf->data = newbuf;
            buf->bufavail += buf->buflen;
            buf->buflen *= 2;
        }

        buf->data[bufused] = chara;
        buf->data[bufused + 1] = '\0';
        buf->bufavail--;
    }
    else {
         switch(buf->overflowPolicy) {
            case STRBUF_APPEND_PARTIAL:
            case STRBUF_ABORT:
                return ERR_INSUFFICIENT_SPACE; 
            case STRBUF_SILENT_DROP:
                break;
            default:
                return ERR_INVALID_STATE;
        }
    }

    return ERR_SUCCESS;
}

static ErrorCode __dbc_strbufAppendFixed(strbuf* buf, const char* data, size_t len) {
    PARAM_CHECK(buf && data, return ERR_ILLEGAL_PARAMS; )

    if (len == 0) { return ERR_SUCCESS; }

    if (!buf->data && !buf->allocator) {
        return ERR_NOT_INITIALIZED;
    }

    size_t bufused = dbc_strlenStrbuf(buf);

     if (dbc_strbufFits(buf, len)) {
        memcpy(buf->data + bufused, data, len);
        buf->data[bufused + len] = '\0';
        buf->bufavail -= len;
     }
     else if (buf->allocator) {
         size_t newSize = buf->buflen == 0 ? 512 : buf->buflen;

         while(newSize - bufused < len + 1) {
             newSize *= 2;
         }

         char* newdata = dbc_allocOrResize(buf->allocator, buf->data, buf->buflen, newSize);
         if (!newdata) { return ERR_ALLOC_FAIL; }

         buf->data = newdata;
         buf->bufavail += newSize - bufused;
         buf->buflen = newSize;

         memcpy(buf->data + bufused, data, len);
         buf->data[bufused + len] = '\0';
         buf->bufavail -= len;
     }
     else {
         switch(buf->overflowPolicy) {
             case STRBUF_APPEND_PARTIAL:
                 dbc_strbufAppendWhatCan(buf, data, len);
                 buf->data[buf->buflen - 1] = '\0';
                 return ERR_INSUFFICIENT_SPACE;
             case STRBUF_ABORT:
                 return ERR_INSUFFICIENT_SPACE;
             case STRBUF_SILENT_DROP:
                 dbc_strbufAppendWhatCan(buf, data, len);
                 buf->data[buf->buflen - 1] = '\0';
                 break;
             default:
                 return ERR_INVALID_STATE;
         }
     }

    return ERR_SUCCESS;
}

ErrorCode dbc_strbufAppendCstr(strbuf* buf, const char* string) {
    size_t stringlen = dbc_strlenC(string);

    return __dbc_strbufAppendFixed(buf, string, stringlen);
}

ErrorCode dbc_strbufAppendStrview(strbuf* buf, strview string) {
    return __dbc_strbufAppendFixed(buf, string.data, string.len);    
}

ErrorCode dbc_strbufAppendStrviewPtr(strbuf* buf, const strview* string) {
    return __dbc_strbufAppendFixed(buf, string->data, string->len);    
}


ErrorCode dbc_strbufAppendStrPtr(strbuf* buf, str* string) {
    return __dbc_strbufAppendFixed(buf, string->data, string->len);    
}

ErrorCode dbc_strbufAppendData(strbuf* buf, const void* data, size_t bytes) {
    return __dbc_strbufAppendFixed(buf, data, bytes);
}

ErrorCode dbc_strbufAppendStream(strbuf* buf, DBCOptStream* stream) {
    ErrorCode code = ERR_SUCCESS;
    DBCOptNumber onum;

    char chunk[512];

    do {
        onum = dbc_streamRead(stream, chunk, sizeof(chunk));

        if (onum.valid) {
            try(dbc_strbufAppendData(buf, chunk, onum.val.size)) {
                return code;
            }
        }
    } while (dbc_streamValidRead(onum));

    return dbc_streamValidClose(onum) ? ERR_SUCCESS : onum.code;
}

#if DBC_OS_WINDOWS
ErrorCode dbc_strbufAppendWChar(strbuf* buf, wchar_t chara) {
    size_t neededSpace = sizeof(chara);
    size_t usedSpace = dbc_strlenStrbuf(buf);
    size_t availSpace = buf->buflen - usedSpace;

    if (availSpace < neededSpace) {
        if (buf->allocator) {
            dbc_vecExpand(buf->allocator, buf->data, buf->buflen) else {
                return ERR_ALLOC_FAIL;
            }

            availSpace = buf->buflen - usedSpace;
        }
        else {
            switch (buf->overflowPolicy) {
            case STRBUF_SILENT_DROP:
                return ERR_SUCCESS;
            case STRBUF_APPEND_PARTIAL:
            case STRBUF_ABORT:
                return ERR_INSUFFICIENT_SPACE;
            }
        }
    }

    memcpy(buf->data + usedSpace, &chara, neededSpace);
    buf->buflen -= neededSpace;

    return ERR_SUCCESS;
}

ErrorCode dbc_strbufAppendWCstr(strbuf* buf, wchar_t* string) {
    ErrorCode code = ERR_SUCCESS;
    while (*string) {
        try(dbc_strbufAppendWChar(buf, *string++)) { return code; }
    }

    return code;
}
#endif

ErrorCode dbc_strbufRollChar(strbuf* buf, char chara) {
    memmove(buf->data, buf->data + 1, dbc_strlenStrbuf(buf) - 1);
    buf->bufavail++;
    return dbc_strbufAppendChar(buf, chara);
}

bool dbc_strbufStartsWith(const strbuf* buf, const char* text) {
    return dbc_strnequalStrbufToC(buf, text, dbc_strlen(text));
}


bool dbc_strbufContainsChar(const strbuf* buf, char character) {
    for(size_t i = 0; i < buf->buflen - buf->bufavail; i++) {
        if (buf->data[i] == character) {
            return true;
        }
    }

    return false;
}

bool dbc_strbufEndsWithChar(const strbuf* buf, char chara) {
    size_t buflen = dbc_strlenStrbuf(buf);
    return buflen == 0 ? false : buf->data[buflen - 1] == chara;
}

void dbc_strbufRemove(strbuf* buf, size_t amt) {
    size_t used = dbc_strlenStrbuf(buf);
    size_t toRemove = MIN(used, amt);
    buf->bufavail += toRemove;

    size_t nowUsed = dbc_strlenStrbuf(buf);
    buf->data[nowUsed] = '\0';
}


void dbc_strbufRemoveBegin(strbuf* buf, size_t amt) {
    size_t toRemove = MIN(amt, dbc_strlen(buf));

    if (toRemove > 0) {
        size_t currentLen = dbc_strlen(buf);
        memcpy(buf->data, buf->data + toRemove, currentLen - toRemove);
        buf->bufavail += amt;
        buf->data[currentLen - toRemove] = '\0';
    }
}

void dbc_strbufTrimEnd(strbuf* buf) {
    size_t blen = dbc_strlenStrbuf(buf);
    size_t space = 0;

    DBC_ASSERT(blen <= SSIZE_MAX, "Numeric overflow");
    for(ssize_t i = (ssize_t)blen - 1; i >= 0; i--) {
        if (!dbc_isWhitespace(buf->data[i])) { break; }
        space++;
    }

    dbc_strbufRemove(buf, space);
}

void dbc_strbufTrimStart(strbuf* buf) {
    while (dbc_strlen(buf) && dbc_isWhitespace(buf->data[0])) {
        dbc_strbufRemoveBegin(buf, 1);
    }
}

void dbc_strbufTrim(strbuf* buf) {
    dbc_strbufTrimEnd(buf);
    dbc_strbufTrimStart(buf);
}

bool dbc_strbufEmpty(const strbuf* buf) {
    return buf->bufavail == buf->buflen;
}

ssize_t dbc_strbufFind(const strbuf* buf, const char* needle) {
    size_t needleLen = dbc_strlenC(needle);
    size_t bufLen = dbc_strlenStrbuf(buf);
    
    if (bufLen < needleLen) { return false; }

    for(size_t i = 0; i < bufLen - needleLen; i++) {
        if (dbc_strnequalCToC(buf->data + i, needle, needleLen)) {
            return (ssize_t)i;
        }
    }

    return -1;
}



DBCOptNumber dbc_strbufReadFromStream(strbuf* buf, DBCOptStream* stream, size_t expected) {
    PARAM_CHECK(buf && stream && expected > 0,
        return (DBCOptNumber){ .code = ERR_ILLEGAL_PARAMS };
    )

    size_t used = buf->buflen - buf->bufavail;
    DBCOptNumber retval;
    retval.type = DBC_NUMBER_SIZE;

    char garbage[512];

    if (buf->bufavail < expected + 1) {
        if (!buf->allocator) { // Fixed size buffer

            switch(buf->overflowPolicy) {
                case STRBUF_APPEND_PARTIAL:
                    retval = dbc_streamRead(stream, buf->data + used, buf->bufavail - 1);
                    if (!dbc_streamValidRead(retval)) { return retval; }
                    buf->data[buf->buflen - 1] = '\0';
                    retval = (DBCOptNumber){ .code = ERR_INSUFFICIENT_SPACE, .type = DBC_NUMBER_SIZE, .val.size = buf->bufavail - 1};
                    return retval;
                case STRBUF_ABORT:
                    retval = (DBCOptNumber){ .code = ERR_INSUFFICIENT_SPACE };
                    return retval;
                case STRBUF_SILENT_DROP:
                    while(expected > 0) {
                        size_t toRead = MIN(sizeof(garbage), expected);
                        dbc_streamRead(stream, garbage, toRead);
                        expected -= toRead;
                    }
                    return (DBCOptNumber){ .code = ERR_SUCCESS };
            }
        }
        else { // Dynamic buffer

            if (buf->buflen == 0) {
                size_t toAlloc = MAX(512, expected + 1);
                char* newbuf = dbc_alloc(buf->allocator, toAlloc);
                if (!newbuf) { return (DBCOptNumber){ .code = ERR_ALLOC_FAIL }; }

                buf->data = newbuf;
                buf->buflen = toAlloc;
                buf->bufavail = toAlloc;
            }
            else {
                size_t doublings = 1;

                while((buf->buflen * 2 * doublings) - used < expected + 1) {
                    doublings++;
                }

                char* newbuf = dbc_realloc(buf->allocator, buf->data, buf->buflen * 2 * doublings);
                if (!newbuf) { return (DBCOptNumber){ .code = ERR_ALLOC_FAIL }; }

                buf->data = newbuf;
                buf->buflen = buf->buflen * 2 * doublings;
                buf->bufavail = buf->buflen - used;
            }
        }
    }

    retval = dbc_streamRead(stream, buf->data + used, expected);
    buf->bufavail -= retval.val.size;
    used += retval.val.size;
    buf->data[used] = '\0';

    return retval;
}


static DBCOptNumber __dbc_sstreamRead(DBCOptStream* self, void* buf, size_t bytes) {
    if (!self->data.pointer) { return (DBCOptNumber){ .code = ERR_STREAM_CLOSED }; }

    DBCOptSStream* sstream = (DBCOptSStream*)self;

    size_t remain = sstream->len - sstream->index;
    size_t toRead = MIN(bytes, remain);

    if (toRead == 0) {
        return (DBCOptNumber){ .code = ERR_END_OF_STREAM };
    }

    const char* src = NULL;

    switch(sstream->type) {
        case 1: src = ((const char*)sstream->base.data.pointer) + sstream->index; break;
        case 2: src = ((const str*)sstream->base.data.pointer)->data + sstream->index; break;
        case 3: src = ((const strview*)sstream->base.data.pointer)->data + sstream->index; break;
        case 4:
            sstream->len = dbc_strlenStrbuf((const strbuf*)sstream->base.data.pointer);
            src = ((const strbuf*)sstream->base.data.pointer)->data + sstream->index;
            break;
        default:
            DBC_ASSERT(false, "sstream in invalid state");
    }

    memcpy(buf, src, toRead);
    sstream->index += toRead;

    return (DBCOptNumber){
        .valid = true,
        .code = ERR_SUCCESS,
        .val.size = toRead
    };
}

static DBCOptNumber __dbc_sstreamWrite(DBCOptStream* self, const void* data, size_t bytes) {
    if (!self->data.pointer) { return (DBCOptNumber){ .code = ERR_STREAM_CLOSED }; }

    DBCOptSStream* stream = (DBCOptSStream*)self;

    if (stream->type == 4) {
        strbuf* buf = (strbuf*)stream->base.data.pointer;
        strview view = { .data = data, .len = bytes };
        
        ErrorCode code = dbc_strbufAppendStrview(buf, view);

        return (DBCOptNumber){
            .valid = true,
            .code = code,
            .type = DBC_NUMBER_SIZE,
            .val.size = bytes
        };
    }
    else {
        return (DBCOptNumber) {
            .code = ERR_WRONG_TYPE
        };
    }
}

static bool __dbc_sstreamIsOpen(DBCOptStream* self) {
    DBCOptSStream* sstream = (DBCOptSStream*)self;

    if (!self->data.pointer) { return false; }

    const char* src = NULL;

    switch(sstream->type) {
        case 1: src = ((const char*)sstream->base.data.pointer) + sstream->index; break;
        case 2: src = ((const str*)sstream->base.data.pointer)->data + sstream->index; break;
        case 3: src = ((const strview*)sstream->base.data.pointer)->data + sstream->index; break;
        case 4:
        {
            const strbuf* buf = (const strbuf*)sstream->base.data.pointer;

            if (buf->allocator) {
                return true;   
            }
            else {
                return sstream->index < buf->buflen - 1;
            }

            break;
        }
        default:
            DBC_ASSERT(false, "sstream in invalid state");
    }

    return src[sstream->index] != '\0';
}

static void dbc_sstreamClose(DBCOptStream* self) {
    DBCOptSStream* sstream = (DBCOptSStream*)self;
    self->data.pointer = NULL;
}

DBCOptSStream dbc_sstreamFromCstr(const char* string) {
    if (!string) { return (DBCOptSStream){ .base = { .code = ERR_ILLEGAL_PARAMS } }; }

    return (DBCOptSStream){
        .base = {
            .valid = true,
            .code = ERR_SUCCESS,
            .data.pointer = (void*)string,
            .read = __dbc_sstreamRead,
            .write = __dbc_sstreamWrite,
            .isOpen = __dbc_sstreamIsOpen,
            .close = dbc_sstreamClose
        },
        .type = 1,
        .len = dbc_strlenC(string)
    };
}

DBCOptSStream dbc_sstreamFromStrPtr(const str* string) {
    if (!string) { return (DBCOptSStream){ .base = { .code = ERR_ILLEGAL_PARAMS } }; }
    
    return (DBCOptSStream){
        .base = {
            .valid = true,
            .code = ERR_SUCCESS,
            .data.pointer = (void*)string,
            .read = __dbc_sstreamRead,
            .write = __dbc_sstreamWrite,
            .isOpen = __dbc_sstreamIsOpen,
            .close = dbc_sstreamClose
        },
        .type = 2,
        .len = string->len
    };
}

DBCOptSStream dbc_sstreamFromStrviewPtr(const strview* string) {
    if (!string) { return (DBCOptSStream){ .base = { .code = ERR_ILLEGAL_PARAMS } }; }
    
    return (DBCOptSStream){
        .base = {
            .valid = true,
            .code = ERR_SUCCESS,
            .data.pointer = (void*)string,
            .read = __dbc_sstreamRead,
            .write = __dbc_sstreamWrite,
            .isOpen = __dbc_sstreamIsOpen,
            .close = dbc_sstreamClose
        },
        .type = 3,
        .len = string->len
    };
}


DBCOptSStream dbc_sstreamFromStrbufPtr(const strbuf* string) {
    if (!string) { return (DBCOptSStream){ .base = { .code = ERR_ILLEGAL_PARAMS } }; }
    
    return (DBCOptSStream){
        .base = {
            .valid = true,
            .code = ERR_SUCCESS,
            .data.pointer = (void*)string,
            .read = __dbc_sstreamRead,
            .write = __dbc_sstreamWrite,
            .isOpen = __dbc_sstreamIsOpen,
            .close = dbc_sstreamClose
        },
        .type = 4,
        .len = dbc_strlenStrbuf(string)
    };
}




































// ########################
// ## Internal Functions ##
// ########################

#define AVX_THRESHOLD 1000

#if DBC_AVX512_BW
int __dbc_vmemcmpAVX512(const void* m1, const void* m2, size_t len) {
    if (len < AVX_THRESHOLD) { // Faster for smaller pieces of memory
        return __dbc_vmemcmpAVX(m1, m2, len);
    }

    const uint8_t* b1 = m1;
    const uint8_t* b2 = m2;

    const size_t vecSize = 64;

    if (len < (vecSize * 2 - 1)) {
        for(size_t i = 0; i < len; i++) {
            if (b1[i] != b2[i]) { return b1[i] < b2[i] ? -1 : 1; }
        }
    }
    else {
        size_t prefix = len % vecSize;
        for(size_t i = 0; i < vecSize; i++) {
            if (b1[i] != b2[i]) { return b1[i] < b2[i] ? -1 : 1; }
        }

        for(size_t i = prefix; i < len; i+=vecSize) {
            vec512i v1 = dbc_vec512i_loadu(&b1[i]);
            vec512i v2 = dbc_vec512i_loadu(&b2[i]);
            vec512i diff = dbc_vec512i_cmp8(v1, v2);

            uint64_t mask = dbc_vec512i_msbmask(diff);
            if (mask != DBC_VEC512I_MASK_ALL) {
                for(size_t j = 0; j < vecSize; j++) {
                    if (b1[i+j] != b2[i+j]) { return b1[i+j] < b2[i+j] ? -1 : 1; }
                }
            }
        }
    }

    return 0;
}

bool __isUnicodeFixedAVX512(const char* text, size_t len) {
    if (len < AVX_THRESHOLD) {
        return __isUnicodeFixedAVX2(text, len);
    }

    size_t unalignedAmt = ((uintptr_t)text) % 64;
    for(size_t i = 0; i < MIN(unalignedAmt, len); i++) {
        if (text[i] & 0x80) { return true; }
    }

    for(size_t i = unalignedAmt; i < len; i += 64) {
        vec512i vec = dbc_vec512i_loadu(&text[i]);
        uint64_t mask = dbc_vec512i_msbmask(vec);
        if (mask) { return true; }
    }

    return false;
}
#endif

#if DBC_AVX2
int __dbc_vmemcmpAVX(const void* m1, const void* m2, size_t len) {
    const uint8_t* b1 = m1;
    const uint8_t* b2 = m2;

    const size_t vecSize = 32;

    if (len < (vecSize * 2 - 1)) {
        for(size_t i = 0; i < len; i++) {
            if (b1[i] != b2[i]) { return b1[i] < b2[i] ? -1 : 1; }
        }
    }
    else {
        size_t prefix = len % vecSize;
        for(size_t i = 0; i < vecSize; i++) {
            if (b1[i] != b2[i]) { return b1[i] < b2[i] ? -1 : 1; }
        }

        for(size_t i = prefix; i < len; i+=vecSize) {
            vec256i v1 = dbc_vec256i_loadu(&b1[i]);
            vec256i v2 = dbc_vec256i_loadu(&b2[i]);
            vec256i diff = dbc_vec256i_cmp8(v1, v2);

            uint32_t mask = dbc_vec256i_msbmask(diff);
            if (mask != DBC_VEC256I_MASK_ALL) {
                for(size_t j = 0; j < vecSize; j++) {
                    if (b1[i+j] != b2[i+j]) { return b1[i+j] < b2[i+j] ? -1 : 1; }
                }
            }
        }
    }

    return 0;
}

bool __isUnicodeFixedAVX2(const char* text, size_t len) {
    size_t unalignedAmt = ((uintptr_t)text) % 32;
    for(size_t i = 0; i < MIN(unalignedAmt, len); i++) {
        if (text[i] & 0x80) { return true; }
    }

    for(size_t i = unalignedAmt; i < len; i += 32) {
        vec256i vec = dbc_vec256i_loadu(&text[i]);
        uint32_t mask = dbc_vec256i_msbmask(vec);
        if (mask) { return true; }
    }

    return false;
}

bool __dbc_isUnicodeDynamicAVX(const char* text) {
    size_t index = 0;

    // Handle unaligned prefix
    size_t unalignedAmt = ((uintptr_t)text) % 32;
    for(size_t i = 0; i < unalignedAmt; i++) {
        if (text[i] == 0) { return false; }
        if (text[i] & 0x80) { return true; }
    }

    const vec256i zeros = dbc_vec256i_zero();

    index = unalignedAmt;
    while(true) {
        vec256i vec = dbc_vec256i_loadu(&text[index]);

        // Check for null term, if so, handle suffix
        vec256i cmp = dbc_vec256i_cmp8(vec, zeros);
        uint32_t mask = dbc_vec256i_msbmask(cmp);
        if (mask) { break; }

        // Check for unicode bits
        mask = dbc_vec256i_msbmask(vec);
        if (mask) { return true; }

        index += 16;
    }

    // Handle suffix
    while(text[index]) {
        if (text[index++] & 0x80) { return true; }
    }

    return false;
}

size_t __dbc_strlenAVX(const char* string) {
    size_t unalignedAmt = ((uintptr_t)string) % 32;
    for(size_t i = 0; i < unalignedAmt; i++) {
        if (string[i] == 0) { return i; }
    }

    const vec256i zeros = dbc_vec256i_zero();
    size_t offset = unalignedAmt;
    while(true) {
        vec256i vec = dbc_vec256i_loadu(&string[offset]);
        vec256i cmp = dbc_vec256i_cmp8(vec, zeros);
        uint32_t mask = dbc_vec256i_msbmask(cmp);

        if (mask) {
            for(size_t i = 0; i < 32; i++) {
                if (!string[offset + i]) { return offset + i; }
            }
        }

        offset += 32;
    }
}
#endif

#if DBC_SSE
int __dbc_vmemcmpSSE(const void* m1, const void* m2, size_t len) {
    const uint8_t* b1 = m1;
    const uint8_t* b2 = m2;

    const size_t vecSize = 16;

    if (len < (vecSize * 2 - 1)) {
        for(size_t i = 0; i < len; i++) {
            if (b1[i] != b2[i]) { return b1[i] < b2[i] ? -1 : 1; }
        }
    }
    else {
        size_t prefix = len % vecSize;
        for(size_t i = 0; i < vecSize; i++) {
            if (b1[i] != b2[i]) { return b1[i] < b2[i] ? -1 : 1; }
        }

        for(size_t i = prefix; i < len; i+=vecSize) {
            vec128i v1 = dbc_vec128i_loadu(&b1[i]);
            vec128i v2 = dbc_vec128i_loadu(&b2[i]);
            vec128i diff = dbc_vec128i_cmp8(v1, v2);

            uint32_t mask = dbc_vec128i_msbmask(diff);
            if (mask != DBC_VEC128I_MASK_ALL) {
                for(size_t j = 0; j < vecSize; j++) {
                    if (b1[i+j] != b2[i+j]) { return b1[i+j] < b2[i+j] ? -1 : 1; }
                }
            }
        }
    }

    return 0;
}

bool __dbc_isUnicodeFixedSSE(const char* text, size_t len) {
    size_t unalignedAmt = ((uintptr_t)text) % 16;
    for(size_t i = 0; i < MIN(unalignedAmt, len); i++) {
        if (text[i] & 0x80) { return true; }
    }

    for(size_t i = unalignedAmt; i < len; i += 16) {
        vec128i vec = dbc_vec128i_loadu(&text[i]);
        uint32_t mask = dbc_vec128i_msbmask(vec);
        if (mask) { return true; }
    }

    return true;
}

bool __dbc_isUnicodeDynamicSSE(const char* text) {
    size_t index = 0;

    // Handle unaligned prefix
    size_t unalignedAmt = ((uintptr_t)text) % 16;
    for(size_t i = 0; i < unalignedAmt; i++) {
        if (text[i] == 0) { return false; }
        if (text[i] & 0x80) { return true; }
    }

    const vec128i zeros = dbc_vec128i_zero();

    index = unalignedAmt;
    while(true) {
        vec128i vec = dbc_vec128i_loadu(&text[index]);

        // Check for null term, if so, handle suffix
        vec128i cmp = dbc_vec128i_cmp8(vec, zeros);
        uint32_t mask = dbc_vec128i_msbmask(cmp);
        if (mask) { break; }

        // Check for unicode bits
        mask = dbc_vec128i_msbmask(vec);
        if (mask) { return true; }

        index += 16;
    }

    // Handle suffix
    while(text[index]) {
        if (text[index++] & 0x80) { return true; }
    }

    return false;
}

size_t __dbc_strlenSSE(const char* string) {
    size_t unalignedAmt = ((uintptr_t)string) % 16;
    for(size_t i = 0; i < unalignedAmt; i++) {
        if (string[i] == 0) { return i; }
    }

    const vec128i zeros = dbc_vec128i_zero();
    size_t offset = unalignedAmt;
    while(true) {
        vec128i vec = dbc_vec128i_loadu(&string[offset]);
        vec128i cmp = dbc_vec128i_cmp8(vec, zeros);
        uint32_t mask = dbc_vec128i_msbmask(cmp);

        if (mask) {
            for(size_t i = 0; i < 16; i++) {
                if (!string[offset + i]) { return offset + i; }
            }
        }

        offset += 16;
    }
}
#endif



bool __dbc_isUnicodeFixed(const char* text, size_t len) {
    #if DBC_AVX512_BW
    return __isUnicodeFixedAVX512(text, len);
    #elif DBC_AVX2
    return __isUnicodeFixedAVX2(text, len);
    #elif DBC_SSE
    return __dbc_isUnicodeFixedSSE(text, len);
    #else
    for(size_t i = 0; i < len; i++) {
        if (text[i] & 0x80) { return true; }
    }
    #endif

    return false;
}

bool __dbc_isUnicodeDynamic(const char* text) {
    // Intentionally omit the AVX512 path

    #if DBC_AVX2
    return __dbc_isUnicodeDynamicAVX(text);
    #elif DBC_SSE
    return __dbc_isUnicodeDynamicSSE(text);
    #else
    while(*text) { if (*text++ & 0x80) { return true; } }
    #endif


    return false;
}

uint32_t __dbc_computeUnicodeFlagsFixed(const char* text, size_t len) {
    uint32_t flags = 0;
    if (__dbc_isUnicodeFixed(text, len)) {
        flags |= DBC_STRFLAG_UNICODE;
    }

    return flags;
}

void __dbc_lazyEvalUnicodeStrviewPtr(strview* view) {
    if (!(view->flags & DBC_STRFLAG_LAZY_UNICODE)) { return; }
    view->flags |= __dbc_computeUnicodeFlagsFixed(view->data, view->len);
    view->flags &= ~DBC_STRFLAG_LAZY_UNICODE;
}


bool __dbc_strequalFA(size_t len, const char* s1, const char* s2) {
    return dbc_memcmp(s1, s2, len) == 0;
}

bool __dbc_strequalCA(size_t len, const char* s1, const char* s2) {
    while(*s1 && *s2 && len) {
        if (*s1 != *s2) { return false; }
        s1++;
        s2++;
        len--;
    }

    return len == 0 || *s1 == *s2;
}

bool __dbc_strequalDA(const char* s1, const char* s2) {
    while(*s1) {
        if (*s1 != *s2) { return false; }
        s1++;
        s2++;
    }

    return *s1 == *s2;
}


bool __dbc_strprefixFA(const char* string, const char* prefix, size_t stringlen, size_t prefixlen) {
    if (prefixlen > stringlen) { return false; }
    return dbc_memcmp(string, prefix, prefixlen) == 0;
}

bool __dbc_strprefixDA(const char* string, const char* prefix) {
    while(*string && *prefix) {
        if (*string++ != *prefix++) {
            return false;
        }
    }

    return *prefix == '\0';
}

bool __dbc_strsuffixFA(const char* string, const char* suffix, size_t stringlen, size_t suffixlen) {
    if (suffixlen > stringlen) { return false; }
    const char* compStart = string + stringlen - suffixlen;
    return memcmp(compStart, suffix, suffixlen) == 0;
}

size_t __dbc_strncpy(char* dest, const char* src, size_t bufsize, size_t maxcopy) {
    size_t i;
    for(i = 0; i < bufsize - 1 && i < maxcopy; i++) {
        dest[i] = src[i];
    }

    dest[i] = '\0';
    return i;
}

str* __dbc_strdup(DBCAllocator* a, const char* start, size_t len) {
    str* retval = dbc_alloc(a, sizeof(str) + len + 1);
    if (!retval) { return retval; }

    retval->allocator = a;
    retval->len = len;
    memcpy(retval->data, start, len);
    retval->data[len] = '\0';
    retval->flags = __dbc_computeUnicodeFlagsFixed(start, len);

    return retval;
}

strview __dbc_strviewSlice(const char* string, size_t stringLen, size_t start, size_t sliceLen) {
    start = MIN(start, stringLen);

    size_t distFromEnd = stringLen - start;
    sliceLen = MIN(sliceLen, distFromEnd);

    return (strview){
        .data = string + start,
        .len = sliceLen,
        .flags = __dbc_computeUnicodeFlagsFixed(string, sliceLen)
    };
}

size_t __dbc_strlen(const char* string) {
    // Intentionally omit the AVX512 path

    #if DBC_AVX2
    return __dbc_strlenAVX(string);
    #elif DBC_SSE
    return __dbc_strlenSSE(string);
    #else
    const char* start = string;
    while(*string++) {}
    return string == start ? 0 : string - start - 1;
    #endif
}

bool __dbc_strcontains(const char* string, const char* needle, size_t stringlen, size_t needlelen) {
    if (needlelen > stringlen) { return false; }

    // +1 to check if the last of the string matches the needle
    for(size_t i = 0; i < stringlen - needlelen + 1; i++) {
        if (dbc_memcmp(string + i, needle, needlelen) == 0) {
            return true;
        }
    }

    return false;
}

ssize_t __dbc_strfind(const char* string, const char* needle, size_t stringlen, size_t needlelen) {
    if (needlelen > stringlen) { return -1; }

    for(ssize_t i = 0; i < stringlen - needlelen; i++) {
        if (dbc_memcmp(string + i, needle, needlelen) == 0) {
            return i;
        }
    }

    return -1;
}

ssize_t __dbc_strfindnext(const char* string, const char* needle, size_t stringlen, size_t needlelen, ssize_t prev) {
    if (needlelen > stringlen) { return -1; }

    ssize_t nlen;
    if (dbc_safeCastus(&nlen, needlelen)) {
        DBC_ERROR("Numeric overflow: needle length");
        return -1;
    }

    for(ssize_t i = prev + nlen; i < stringlen - needlelen; i++) {
        if (dbc_memcmp(string + i, needle, needlelen) == 0) {
            return i;
        }
    }

    return -1;
}

strtoken __dbc_strtok(const char* string, const char* delim, size_t stringlen, size_t delimlen) {
    if (delimlen == 0) { return (strtoken){0}; }
    if (stringlen == 0) {
        return (strtoken){
            .data = string,
            .start = string,
        };
    }

    // Search for the delimiter
    size_t iterLength = dbc_satSubus(stringlen, delimlen);
    for(size_t i = 0; i < iterLength; i++) {
        if (dbc_memcmp(string + i, delim, delimlen) == 0) {
            return (strtoken){
                .data = string,
                .start = string,
                .len = i,
                .parentLen = stringlen,
                .flags = __dbc_computeUnicodeFlagsFixed(string, i)
            };
        }
    }

    // If not found, return the whole string
    strtoken ret = {
        .data = string,
        .start = string,
        .len = stringlen,
        .parentLen = stringlen,
        .flags = __dbc_computeUnicodeFlagsFixed(string, stringlen)
    };

    return ret;
}

strtoken __dbc_strokNext(const char* delim, size_t delimLen, const strtoken* prev) {
    if (prev->start == NULL) { return (strtoken){0}; }

    // Compute how much space we've used, to find the start of the next token's read area
    uintptr_t distToTokStart = (uintptr_t)prev->data - (uintptr_t)prev->start;
    size_t tokLen = prev->len;
    size_t extra = 0;

    const char* readStart = prev->data + prev->len;

    if (distToTokStart + tokLen != prev->parentLen) { // Account for the delimiter that may be left
        if (dbc_memcmp(readStart, delim, delimLen) == 0) {
            extra += delimLen;
            readStart += delimLen;
        }
    }

    // Compute how much of the string remains
    size_t remain = dbc_satSubus(prev->parentLen, distToTokStart + tokLen + extra);
    if (remain == 0) {
        return (strtoken){0};
    }
    else if (delimLen >= remain) {
        return (strtoken){
            .data = readStart,
            .len = remain,
            .start = prev->start,
            .parentLen = prev->parentLen,
            .flags = __dbc_computeUnicodeFlagsFixed(readStart, remain)
        };
    }


    // Search for the delimiter
    size_t iterLength = dbc_satSubus(remain, delimLen);
    for(size_t i = 0; i < iterLength; i++) {
        if (dbc_memcmp(readStart + i, delim, delimLen) == 0) {
            return (strtoken){
                .data = readStart,
                .start = prev->start,
                .len = i,
                .parentLen = prev->parentLen,
                .flags = __dbc_computeUnicodeFlagsFixed(readStart, i)
            };
        }
    }

    return (strtoken){
        .data = readStart,
        .len = remain,
        .start = prev->start,
        .parentLen = prev->parentLen,
        .flags = __dbc_computeUnicodeFlagsFixed(readStart, remain)
    };
}









































// ###############
// ## TEMPLATES ##
// ###############

//[[[STRNCPY]]]
size_t dbc_strncpyC(char* dest, const char* string, size_t len) {
    if (!dest || len == 0 || !string) { return 0; }
    return __dbc_strncpy(dest, string, len, __dbc_strlen(string));
}
size_t dbc_strncpyStr(char* dest, const str* string, size_t len) {
    if (!dest || len == 0 || !string) { return 0; }
    return __dbc_strncpy(dest, string->data, len, string->len);
}
size_t dbc_strncpyStrbuf(char* dest, const strbuf* string, size_t len) {
    if (!dest || len == 0 || !string) { return 0; }
    return __dbc_strncpy(dest, string->data, len, string->buflen - string->bufavail);
}
size_t dbc_strncpyStrviewPtr(char* dest, const strview* string, size_t len) {
    if (!dest || len == 0 || !string) { return 0; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    return __dbc_strncpy(dest, string->data, len, string->len);
}
size_t dbc_strncpyStrview(char* dest, strview string, size_t len) {
    if (!dest || len == 0) { return 0; }
    return __dbc_strncpy(dest, string.data, len, string.len);
}
//[[[END]]]

//[[[STRDUP]]]
str* dbc_strdupC(DBCAllocator* alloc, const char* string) {
    str* cpy = __dbc_strdup(alloc, string, __dbc_strlen(string));

    bool unicode = __dbc_isUnicodeDynamic(string);
    if (unicode) {
        cpy->flags |= DBC_STRFLAG_UNICODE;
    }

    return cpy;
}
str* dbc_strdupStr(DBCAllocator* alloc, const str* string) {
    str* cpy = __dbc_strdup(alloc, string->data, string->len);

    bool unicode = string->flags & DBC_STRFLAG_UNICODE;
    if (unicode) {
        cpy->flags |= DBC_STRFLAG_UNICODE;
    }

    return cpy;
}
str* dbc_strdupStrbuf(DBCAllocator* alloc, const strbuf* string) {
    str* cpy = __dbc_strdup(alloc, string->data, string->buflen - string->bufavail);

    bool unicode = string->flags & DBC_STRFLAG_UNICODE;
    if (unicode) {
        cpy->flags |= DBC_STRFLAG_UNICODE;
    }

    return cpy;
}
str* dbc_strdupStrviewPtr(DBCAllocator* alloc, const strview* string) {
    str* cpy = __dbc_strdup(alloc, string->data, string->len);

    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    bool unicode = string->flags & DBC_STRFLAG_UNICODE;
    if (unicode) {
        cpy->flags |= DBC_STRFLAG_UNICODE;
    }

    return cpy;
}
str* dbc_strdupStrview(DBCAllocator* alloc, strview string) {
    str* cpy = __dbc_strdup(alloc, string.data, string.len);

    bool unicode;
    if (string.flags & DBC_STRFLAG_LAZY_UNICODE) {
        unicode = __dbc_isUnicodeFixed(string.data, string.len);
    }
    else {
        unicode = string.flags & DBC_STRFLAG_UNICODE;
    }
    if (unicode) {
        cpy->flags |= DBC_STRFLAG_UNICODE;
    }

    return cpy;
}
//[[[END]]]

//[[[STRVIEWFROM]]]
strview dbc_strviewFromC(const char* string) {
    if (!string) { return (strview){0}; }
    strview ret = {
        .data = string,
        .len = __dbc_strlen(string)
    };

    bool unicode = __dbc_isUnicodeDynamic(string);
    if (unicode) {
        ret.flags |= DBC_STRFLAG_UNICODE;
    }

    return ret;
}
strview dbc_strviewFromStr(const str* string) {
    if (!string) { return (strview){0}; }
    strview ret = {
        .data = string->data,
        .len = string->len
    };

    bool unicode = string->flags & DBC_STRFLAG_UNICODE;
    if (unicode) {
        ret.flags |= DBC_STRFLAG_UNICODE;
    }

    return ret;
}
strview dbc_strviewFromStrbuf(const strbuf* string) {
    if (!string) { return (strview){0}; }
    strview ret = {
        .data = string->data,
        .len = string->buflen - string->bufavail
    };

    bool unicode = string->flags & DBC_STRFLAG_UNICODE;
    if (unicode) {
        ret.flags |= DBC_STRFLAG_UNICODE;
    }

    return ret;
}
strview dbc_strviewFromStrviewPtr(const strview* string) {
    if (!string) { return (strview){0}; }
    strview ret = {
        .data = string->data,
        .len = string->len
    };

    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    bool unicode = string->flags & DBC_STRFLAG_UNICODE;
    if (unicode) {
        ret.flags |= DBC_STRFLAG_UNICODE;
    }

    return ret;
}
strview dbc_strviewFromStrview(strview string) {
    strview ret = {
        .data = string.data,
        .len = string.len
    };

    bool unicode;
    if (string.flags & DBC_STRFLAG_LAZY_UNICODE) {
        unicode = __dbc_isUnicodeFixed(string.data, string.len);
    }
    else {
        unicode = string.flags & DBC_STRFLAG_UNICODE;
    }
    if (unicode) {
        ret.flags |= DBC_STRFLAG_UNICODE;
    }

    return ret;
}
//[[[END]]]

//[[[STRVIEWSLICE]]]
strview dbc_strviewSliceC(const char* string, size_t start, size_t len) {
    if (!string || len == 0) { return (strview){0}; }
    return __dbc_strviewSlice(string, __dbc_strlen(string), start, len);
}
strview dbc_strviewSliceStr(const str* string, size_t start, size_t len) {
    if (!string || len == 0) { return (strview){0}; }
    return __dbc_strviewSlice(string->data, string->len, start, len);
}
strview dbc_strviewSliceStrbuf(const strbuf* string, size_t start, size_t len) {
    if (!string || len == 0) { return (strview){0}; }
    return __dbc_strviewSlice(string->data, string->buflen - string->bufavail, start, len);
}
strview dbc_strviewSliceStrviewPtr(const strview* string, size_t start, size_t len) {
    if (!string || len == 0) { return (strview){0}; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    return __dbc_strviewSlice(string->data, string->len, start, len);
}
strview dbc_strviewSliceStrview(strview string, size_t start, size_t len) {
    if (len == 0) { return (strview){0}; }
    return __dbc_strviewSlice(string.data, string.len, start, len);
}
//[[[END]]]

//[[[ISUNICODE]]]
bool dbc_isUnicodeC(const char* string) {
    if (!string) { return false; }
    bool unicode = __dbc_isUnicodeDynamic(string);
    return unicode;
}
bool dbc_isUnicodeStr(const str* string) {
    if (!string) { return false; }
    bool unicode = string->flags & DBC_STRFLAG_UNICODE;
    return unicode;
}
bool dbc_isUnicodeStrbuf(const strbuf* string) {
    if (!string) { return false; }
    bool unicode = string->flags & DBC_STRFLAG_UNICODE;
    return unicode;
}
bool dbc_isUnicodeStrviewPtr(const strview* string) {
    if (!string) { return false; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    bool unicode = string->flags & DBC_STRFLAG_UNICODE;
    return unicode;
}
bool dbc_isUnicodeStrview(strview string) {
    bool unicode;
    if (string.flags & DBC_STRFLAG_LAZY_UNICODE) {
        unicode = __dbc_isUnicodeFixed(string.data, string.len);
    }
    else {
        unicode = string.flags & DBC_STRFLAG_UNICODE;
    }
    return unicode;
}
//[[[END]]]

//[[[STRLEN]]]
size_t dbc_strlenC(const char* string) {
    if (!string) { return 0; }
    return __dbc_strlen(string);
}
size_t dbc_strlenStr(const str* string) {
    if (!string) { return 0; }
    return string->len;
}
size_t dbc_strlenStrbuf(const strbuf* string) {
    if (!string) { return 0; }
    return string->buflen - string->bufavail;
}
size_t dbc_strlenStrviewPtr(const strview* string) {
    if (!string) { return 0; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    return string->len;
}
size_t dbc_strlenStrview(strview string) {
    return string.len;
}
//[[[END]]]


//[[[STREQUAL]]]
bool dbc_strequalCToC(const char* str1, const char* str2) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalDA(str1, str2);
}
bool dbc_strequalCToStr(const char* str1, const str* str2) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalFA(str2->len, str1, str2->data);
}
bool dbc_strequalCToStrbuf(const char* str1, const strbuf* str2) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalFA(str2->buflen - str2->bufavail, str1, str2->data);
}
bool dbc_strequalCToStrviewPtr(const char* str1, const strview* str2) {
    if (!str1 || !str2) { return false; }
    if (str2->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)str2);  }
    return __dbc_strequalFA(str2->len, str1, str2->data);
}
bool dbc_strequalCToStrview(const char* str1, strview str2) {
    if (!str1) { return false; }
    return __dbc_strequalFA(str2.len, str1, str2.data);
}
bool dbc_strequalStrToC(const str* str1, const char* str2) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalFA(str1->len, str1->data, str2);
}
bool dbc_strequalStrToStr(const str* str1, const str* str2) {
    if (!str1 || !str2) { return false; }
    if (str1->len != str2->len) { return false; }
    return __dbc_strequalFA(str1->len, str1->data, str2->data);
}
bool dbc_strequalStrToStrbuf(const str* str1, const strbuf* str2) {
    if (!str1 || !str2) { return false; }
    if (str1->len != str2->buflen - str2->bufavail) { return false; }
    return __dbc_strequalFA(str1->len, str1->data, str2->data);
}
bool dbc_strequalStrToStrviewPtr(const str* str1, const strview* str2) {
    if (!str1 || !str2) { return false; }
    if (str2->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)str2);  }
    if (str1->len != str2->len) { return false; }
    return __dbc_strequalFA(str1->len, str1->data, str2->data);
}
bool dbc_strequalStrToStrview(const str* str1, strview str2) {
    if (!str1) { return false; }
    if (str1->len != str2.len) { return false; }
    return __dbc_strequalFA(str1->len, str1->data, str2.data);
}
bool dbc_strequalStrbufToC(const strbuf* str1, const char* str2) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalFA(str1->buflen - str1->bufavail, str1->data, str2);
}
bool dbc_strequalStrbufToStr(const strbuf* str1, const str* str2) {
    if (!str1 || !str2) { return false; }
    if (str1->buflen - str1->bufavail != str2->len) { return false; }
    return __dbc_strequalFA(str1->buflen - str1->bufavail, str1->data, str2->data);
}
bool dbc_strequalStrbufToStrbuf(const strbuf* str1, const strbuf* str2) {
    if (!str1 || !str2) { return false; }
    if (str1->buflen - str1->bufavail != str2->buflen - str2->bufavail) { return false; }
    return __dbc_strequalFA(str1->buflen - str1->bufavail, str1->data, str2->data);
}
bool dbc_strequalStrbufToStrviewPtr(const strbuf* str1, const strview* str2) {
    if (!str1 || !str2) { return false; }
    if (str2->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)str2);  }
    if (str1->buflen - str1->bufavail != str2->len) { return false; }
    return __dbc_strequalFA(str1->buflen - str1->bufavail, str1->data, str2->data);
}
bool dbc_strequalStrbufToStrview(const strbuf* str1, strview str2) {
    if (!str1) { return false; }
    if (str1->buflen - str1->bufavail != str2.len) { return false; }
    return __dbc_strequalFA(str1->buflen - str1->bufavail, str1->data, str2.data);
}
bool dbc_strequalStrviewPtrToC(const strview* str1, const char* str2) {
    if (!str1 || !str2) { return false; }
    if (str1->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)str1);  }
    return __dbc_strequalFA(str1->len, str1->data, str2);
}
bool dbc_strequalStrviewPtrToStr(const strview* str1, const str* str2) {
    if (!str1 || !str2) { return false; }
    if (str1->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)str1);  }
    if (str1->len != str2->len) { return false; }
    return __dbc_strequalFA(str1->len, str1->data, str2->data);
}
bool dbc_strequalStrviewPtrToStrbuf(const strview* str1, const strbuf* str2) {
    if (!str1 || !str2) { return false; }
    if (str1->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)str1);  }
    if (str1->len != str2->buflen - str2->bufavail) { return false; }
    return __dbc_strequalFA(str1->len, str1->data, str2->data);
}
bool dbc_strequalStrviewPtrToStrviewPtr(const strview* str1, const strview* str2) {
    if (!str1 || !str2) { return false; }
    if (str1->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)str1);  }
    if (str2->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)str2);  }
    if (str1->len != str2->len) { return false; }
    return __dbc_strequalFA(str1->len, str1->data, str2->data);
}
bool dbc_strequalStrviewPtrToStrview(const strview* str1, strview str2) {
    if (!str1) { return false; }
    if (str1->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)str1);  }
    if (str1->len != str2.len) { return false; }
    return __dbc_strequalFA(str1->len, str1->data, str2.data);
}
bool dbc_strequalStrviewToC(strview str1, const char* str2) {
    if (!str2) { return false; }
    return __dbc_strequalFA(str1.len, str1.data, str2);
}
bool dbc_strequalStrviewToStr(strview str1, const str* str2) {
    if (!str2) { return false; }
    if (str1.len != str2->len) { return false; }
    return __dbc_strequalFA(str1.len, str1.data, str2->data);
}
bool dbc_strequalStrviewToStrbuf(strview str1, const strbuf* str2) {
    if (!str2) { return false; }
    if (str1.len != str2->buflen - str2->bufavail) { return false; }
    return __dbc_strequalFA(str1.len, str1.data, str2->data);
}
bool dbc_strequalStrviewToStrviewPtr(strview str1, const strview* str2) {
    if (!str2) { return false; }
    if (str2->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)str2);  }
    if (str1.len != str2->len) { return false; }
    return __dbc_strequalFA(str1.len, str1.data, str2->data);
}
bool dbc_strequalStrviewToStrview(strview str1, strview str2) {
    if (str1.len != str2.len) { return false; }
    return __dbc_strequalFA(str1.len, str1.data, str2.data);
}
//[[[END]]]

//[[[STRNEQUAL]]]
bool dbc_strnequalCToC(const char* str1, const char* str2, size_t len) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalCA(len, str1, str2);
}
bool dbc_strnequalCToStr(const char* str1, const str* str2, size_t len) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalCA(len, str1, str2->data);
}
bool dbc_strnequalCToStrbuf(const char* str1, const strbuf* str2, size_t len) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalCA(len, str1, str2->data);
}
bool dbc_strnequalCToStrviewPtr(const char* str1, const strview* str2, size_t len) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalCA(len, str1, str2->data);
}
bool dbc_strnequalCToStrview(const char* str1, strview str2, size_t len) {
    if (!str1) { return false; }
    return __dbc_strequalCA(len, str1, str2.data);
}
bool dbc_strnequalStrToC(const str* str1, const char* str2, size_t len) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalCA(len, str1->data, str2);
}
bool dbc_strnequalStrToStr(const str* str1, const str* str2, size_t len) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalCA(len, str1->data, str2->data);
}
bool dbc_strnequalStrToStrbuf(const str* str1, const strbuf* str2, size_t len) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalCA(len, str1->data, str2->data);
}
bool dbc_strnequalStrToStrviewPtr(const str* str1, const strview* str2, size_t len) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalCA(len, str1->data, str2->data);
}
bool dbc_strnequalStrToStrview(const str* str1, strview str2, size_t len) {
    if (!str1) { return false; }
    return __dbc_strequalCA(len, str1->data, str2.data);
}
bool dbc_strnequalStrbufToC(const strbuf* str1, const char* str2, size_t len) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalCA(len, str1->data, str2);
}
bool dbc_strnequalStrbufToStr(const strbuf* str1, const str* str2, size_t len) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalCA(len, str1->data, str2->data);
}
bool dbc_strnequalStrbufToStrbuf(const strbuf* str1, const strbuf* str2, size_t len) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalCA(len, str1->data, str2->data);
}
bool dbc_strnequalStrbufToStrviewPtr(const strbuf* str1, const strview* str2, size_t len) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalCA(len, str1->data, str2->data);
}
bool dbc_strnequalStrbufToStrview(const strbuf* str1, strview str2, size_t len) {
    if (!str1) { return false; }
    return __dbc_strequalCA(len, str1->data, str2.data);
}
bool dbc_strnequalStrviewPtrToC(const strview* str1, const char* str2, size_t len) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalCA(len, str1->data, str2);
}
bool dbc_strnequalStrviewPtrToStr(const strview* str1, const str* str2, size_t len) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalCA(len, str1->data, str2->data);
}
bool dbc_strnequalStrviewPtrToStrbuf(const strview* str1, const strbuf* str2, size_t len) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalCA(len, str1->data, str2->data);
}
bool dbc_strnequalStrviewPtrToStrviewPtr(const strview* str1, const strview* str2, size_t len) {
    if (!str1 || !str2) { return false; }
    return __dbc_strequalCA(len, str1->data, str2->data);
}
bool dbc_strnequalStrviewPtrToStrview(const strview* str1, strview str2, size_t len) {
    if (!str1) { return false; }
    return __dbc_strequalCA(len, str1->data, str2.data);
}
bool dbc_strnequalStrviewToC(strview str1, const char* str2, size_t len) {
    if (!str2) { return false; }
    return __dbc_strequalCA(len, str1.data, str2);
}
bool dbc_strnequalStrviewToStr(strview str1, const str* str2, size_t len) {
    if (!str2) { return false; }
    return __dbc_strequalCA(len, str1.data, str2->data);
}
bool dbc_strnequalStrviewToStrbuf(strview str1, const strbuf* str2, size_t len) {
    if (!str2) { return false; }
    return __dbc_strequalCA(len, str1.data, str2->data);
}
bool dbc_strnequalStrviewToStrviewPtr(strview str1, const strview* str2, size_t len) {
    if (!str2) { return false; }
    return __dbc_strequalCA(len, str1.data, str2->data);
}
bool dbc_strnequalStrviewToStrview(strview str1, strview str2, size_t len) {
    return __dbc_strequalCA(len, str1.data, str2.data);
}
//[[[END]]]

//[[[STRPREFIX]]]
bool dbc_strprefixCToC(const char* string, const char* prefix) {
    if (!string || !prefix) { return false; }
    return __dbc_strprefixDA(string, prefix);
}
bool dbc_strprefixCToStr(const char* string, const str* prefix) {
    if (!string || !prefix) { return false; }
    return __dbc_strprefixDA(string, prefix->data);
}
bool dbc_strprefixCToStrbuf(const char* string, const strbuf* prefix) {
    if (!string || !prefix) { return false; }
    return __dbc_strprefixDA(string, prefix->data);
}
bool dbc_strprefixCToStrviewPtr(const char* string, const strview* prefix) {
    if (!string || !prefix) { return false; }
    return __dbc_strprefixDA(string, prefix->data);
}
bool dbc_strprefixCToStrview(const char* string, strview prefix) {
    if (!string) { return false; }
    return __dbc_strprefixDA(string, prefix.data);
}
bool dbc_strprefixStrToC(const str* string, const char* prefix) {
    if (!string || !prefix) { return false; }
    return __dbc_strprefixDA(string->data, prefix);
}
bool dbc_strprefixStrToStr(const str* string, const str* prefix) {
    if (!string || !prefix) { return false; }
    return __dbc_strprefixFA(string->data, prefix->data, string->len, prefix->len);
}
bool dbc_strprefixStrToStrbuf(const str* string, const strbuf* prefix) {
    if (!string || !prefix) { return false; }
    return __dbc_strprefixFA(string->data, prefix->data, string->len, prefix->buflen - prefix->bufavail);
}
bool dbc_strprefixStrToStrviewPtr(const str* string, const strview* prefix) {
    if (!string || !prefix) { return false; }
    return __dbc_strprefixFA(string->data, prefix->data, string->len, prefix->len);
}
bool dbc_strprefixStrToStrview(const str* string, strview prefix) {
    if (!string) { return false; }
    return __dbc_strprefixFA(string->data, prefix.data, string->len, prefix.len);
}
bool dbc_strprefixStrbufToC(const strbuf* string, const char* prefix) {
    if (!string || !prefix) { return false; }
    return __dbc_strprefixDA(string->data, prefix);
}
bool dbc_strprefixStrbufToStr(const strbuf* string, const str* prefix) {
    if (!string || !prefix) { return false; }
    return __dbc_strprefixFA(string->data, prefix->data, string->buflen - string->bufavail, prefix->len);
}
bool dbc_strprefixStrbufToStrbuf(const strbuf* string, const strbuf* prefix) {
    if (!string || !prefix) { return false; }
    return __dbc_strprefixFA(string->data, prefix->data, string->buflen - string->bufavail, prefix->buflen - prefix->bufavail);
}
bool dbc_strprefixStrbufToStrviewPtr(const strbuf* string, const strview* prefix) {
    if (!string || !prefix) { return false; }
    return __dbc_strprefixFA(string->data, prefix->data, string->buflen - string->bufavail, prefix->len);
}
bool dbc_strprefixStrbufToStrview(const strbuf* string, strview prefix) {
    if (!string) { return false; }
    return __dbc_strprefixFA(string->data, prefix.data, string->buflen - string->bufavail, prefix.len);
}
bool dbc_strprefixStrviewPtrToC(const strview* string, const char* prefix) {
    if (!string || !prefix) { return false; }
    return __dbc_strprefixDA(string->data, prefix);
}
bool dbc_strprefixStrviewPtrToStr(const strview* string, const str* prefix) {
    if (!string || !prefix) { return false; }
    return __dbc_strprefixFA(string->data, prefix->data, string->len, prefix->len);
}
bool dbc_strprefixStrviewPtrToStrbuf(const strview* string, const strbuf* prefix) {
    if (!string || !prefix) { return false; }
    return __dbc_strprefixFA(string->data, prefix->data, string->len, prefix->buflen - prefix->bufavail);
}
bool dbc_strprefixStrviewPtrToStrviewPtr(const strview* string, const strview* prefix) {
    if (!string || !prefix) { return false; }
    return __dbc_strprefixFA(string->data, prefix->data, string->len, prefix->len);
}
bool dbc_strprefixStrviewPtrToStrview(const strview* string, strview prefix) {
    if (!string) { return false; }
    return __dbc_strprefixFA(string->data, prefix.data, string->len, prefix.len);
}
bool dbc_strprefixStrviewToC(strview string, const char* prefix) {
    if (!prefix) { return false; }
    return __dbc_strprefixDA(string.data, prefix);
}
bool dbc_strprefixStrviewToStr(strview string, const str* prefix) {
    if (!prefix) { return false; }
    return __dbc_strprefixFA(string.data, prefix->data, string.len, prefix->len);
}
bool dbc_strprefixStrviewToStrbuf(strview string, const strbuf* prefix) {
    if (!prefix) { return false; }
    return __dbc_strprefixFA(string.data, prefix->data, string.len, prefix->buflen - prefix->bufavail);
}
bool dbc_strprefixStrviewToStrviewPtr(strview string, const strview* prefix) {
    if (!prefix) { return false; }
    return __dbc_strprefixFA(string.data, prefix->data, string.len, prefix->len);
}
bool dbc_strprefixStrviewToStrview(strview string, strview prefix) {
    return __dbc_strprefixFA(string.data, prefix.data, string.len, prefix.len);
}
//[[[END]]]

//[[[STRSUFFIX]]]
bool dbc_strsuffixCToC(const char* string, const char* suffix) {
    if (!string || !suffix) { return false; }

    size_t stringLen = __dbc_strlen(string);
    size_t sufLen = __dbc_strlen(suffix);

    return __dbc_strsuffixFA(string, suffix, stringLen, sufLen);
}
bool dbc_strsuffixCToStr(const char* string, const str* suffix) {
    if (!string || !suffix) { return false; }

    size_t stringLen = __dbc_strlen(string);
    size_t sufLen = suffix->len;

    return __dbc_strsuffixFA(string, suffix->data, stringLen, sufLen);
}
bool dbc_strsuffixCToStrbuf(const char* string, const strbuf* suffix) {
    if (!string || !suffix) { return false; }

    size_t stringLen = __dbc_strlen(string);
    size_t sufLen = suffix->buflen - suffix->bufavail;

    return __dbc_strsuffixFA(string, suffix->data, stringLen, sufLen);
}
bool dbc_strsuffixCToStrviewPtr(const char* string, const strview* suffix) {
    if (!string || !suffix) { return false; }

    size_t stringLen = __dbc_strlen(string);
    size_t sufLen = suffix->len;

    return __dbc_strsuffixFA(string, suffix->data, stringLen, sufLen);
}
bool dbc_strsuffixCToStrview(const char* string, strview suffix) {
    if (!string) { return false; }

    size_t stringLen = __dbc_strlen(string);
    size_t sufLen = suffix.len;

    return __dbc_strsuffixFA(string, suffix.data, stringLen, sufLen);
}
bool dbc_strsuffixStrToC(const str* string, const char* suffix) {
    if (!string || !suffix) { return false; }

    size_t stringLen = string->len;
    size_t sufLen = __dbc_strlen(suffix);

    return __dbc_strsuffixFA(string->data, suffix, stringLen, sufLen);
}
bool dbc_strsuffixStrToStr(const str* string, const str* suffix) {
    if (!string || !suffix) { return false; }

    size_t stringLen = string->len;
    size_t sufLen = suffix->len;

    return __dbc_strsuffixFA(string->data, suffix->data, stringLen, sufLen);
}
bool dbc_strsuffixStrToStrbuf(const str* string, const strbuf* suffix) {
    if (!string || !suffix) { return false; }

    size_t stringLen = string->len;
    size_t sufLen = suffix->buflen - suffix->bufavail;

    return __dbc_strsuffixFA(string->data, suffix->data, stringLen, sufLen);
}
bool dbc_strsuffixStrToStrviewPtr(const str* string, const strview* suffix) {
    if (!string || !suffix) { return false; }

    size_t stringLen = string->len;
    size_t sufLen = suffix->len;

    return __dbc_strsuffixFA(string->data, suffix->data, stringLen, sufLen);
}
bool dbc_strsuffixStrToStrview(const str* string, strview suffix) {
    if (!string) { return false; }

    size_t stringLen = string->len;
    size_t sufLen = suffix.len;

    return __dbc_strsuffixFA(string->data, suffix.data, stringLen, sufLen);
}
bool dbc_strsuffixStrbufToC(const strbuf* string, const char* suffix) {
    if (!string || !suffix) { return false; }

    size_t stringLen = string->buflen - string->bufavail;
    size_t sufLen = __dbc_strlen(suffix);

    return __dbc_strsuffixFA(string->data, suffix, stringLen, sufLen);
}
bool dbc_strsuffixStrbufToStr(const strbuf* string, const str* suffix) {
    if (!string || !suffix) { return false; }

    size_t stringLen = string->buflen - string->bufavail;
    size_t sufLen = suffix->len;

    return __dbc_strsuffixFA(string->data, suffix->data, stringLen, sufLen);
}
bool dbc_strsuffixStrbufToStrbuf(const strbuf* string, const strbuf* suffix) {
    if (!string || !suffix) { return false; }

    size_t stringLen = string->buflen - string->bufavail;
    size_t sufLen = suffix->buflen - suffix->bufavail;

    return __dbc_strsuffixFA(string->data, suffix->data, stringLen, sufLen);
}
bool dbc_strsuffixStrbufToStrviewPtr(const strbuf* string, const strview* suffix) {
    if (!string || !suffix) { return false; }

    size_t stringLen = string->buflen - string->bufavail;
    size_t sufLen = suffix->len;

    return __dbc_strsuffixFA(string->data, suffix->data, stringLen, sufLen);
}
bool dbc_strsuffixStrbufToStrview(const strbuf* string, strview suffix) {
    if (!string) { return false; }

    size_t stringLen = string->buflen - string->bufavail;
    size_t sufLen = suffix.len;

    return __dbc_strsuffixFA(string->data, suffix.data, stringLen, sufLen);
}
bool dbc_strsuffixStrviewPtrToC(const strview* string, const char* suffix) {
    if (!string || !suffix) { return false; }

    size_t stringLen = string->len;
    size_t sufLen = __dbc_strlen(suffix);

    return __dbc_strsuffixFA(string->data, suffix, stringLen, sufLen);
}
bool dbc_strsuffixStrviewPtrToStr(const strview* string, const str* suffix) {
    if (!string || !suffix) { return false; }

    size_t stringLen = string->len;
    size_t sufLen = suffix->len;

    return __dbc_strsuffixFA(string->data, suffix->data, stringLen, sufLen);
}
bool dbc_strsuffixStrviewPtrToStrbuf(const strview* string, const strbuf* suffix) {
    if (!string || !suffix) { return false; }

    size_t stringLen = string->len;
    size_t sufLen = suffix->buflen - suffix->bufavail;

    return __dbc_strsuffixFA(string->data, suffix->data, stringLen, sufLen);
}
bool dbc_strsuffixStrviewPtrToStrviewPtr(const strview* string, const strview* suffix) {
    if (!string || !suffix) { return false; }

    size_t stringLen = string->len;
    size_t sufLen = suffix->len;

    return __dbc_strsuffixFA(string->data, suffix->data, stringLen, sufLen);
}
bool dbc_strsuffixStrviewPtrToStrview(const strview* string, strview suffix) {
    if (!string) { return false; }

    size_t stringLen = string->len;
    size_t sufLen = suffix.len;

    return __dbc_strsuffixFA(string->data, suffix.data, stringLen, sufLen);
}
bool dbc_strsuffixStrviewToC(strview string, const char* suffix) {
    if (!suffix) { return false; }

    size_t stringLen = string.len;
    size_t sufLen = __dbc_strlen(suffix);

    return __dbc_strsuffixFA(string.data, suffix, stringLen, sufLen);
}
bool dbc_strsuffixStrviewToStr(strview string, const str* suffix) {
    if (!suffix) { return false; }

    size_t stringLen = string.len;
    size_t sufLen = suffix->len;

    return __dbc_strsuffixFA(string.data, suffix->data, stringLen, sufLen);
}
bool dbc_strsuffixStrviewToStrbuf(strview string, const strbuf* suffix) {
    if (!suffix) { return false; }

    size_t stringLen = string.len;
    size_t sufLen = suffix->buflen - suffix->bufavail;

    return __dbc_strsuffixFA(string.data, suffix->data, stringLen, sufLen);
}
bool dbc_strsuffixStrviewToStrviewPtr(strview string, const strview* suffix) {
    if (!suffix) { return false; }

    size_t stringLen = string.len;
    size_t sufLen = suffix->len;

    return __dbc_strsuffixFA(string.data, suffix->data, stringLen, sufLen);
}
bool dbc_strsuffixStrviewToStrview(strview string, strview suffix) {

    size_t stringLen = string.len;
    size_t sufLen = suffix.len;

    return __dbc_strsuffixFA(string.data, suffix.data, stringLen, sufLen);
}
//[[[END]]]

//[[[STRCONTAINS]]]
bool dbc_strcontainsCToC(const char* string, const char* needle) {
    if (!string || !needle) { return false; }
    return __dbc_strcontains(string, needle, __dbc_strlen(string), __dbc_strlen(needle));
}
bool dbc_strcontainsCToStr(const char* string, const str* needle) {
    if (!string || !needle) { return false; }
    return __dbc_strcontains(string, needle->data, __dbc_strlen(string), needle->len);
}
bool dbc_strcontainsCToStrbuf(const char* string, const strbuf* needle) {
    if (!string || !needle) { return false; }
    return __dbc_strcontains(string, needle->data, __dbc_strlen(string), needle->buflen - needle->bufavail);
}
bool dbc_strcontainsCToStrviewPtr(const char* string, const strview* needle) {
    if (!string || !needle) { return false; }
    if (needle->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)needle); }
    return __dbc_strcontains(string, needle->data, __dbc_strlen(string), needle->len);
}
bool dbc_strcontainsCToStrview(const char* string, strview needle) {
    if (!string) { return false; }
    return __dbc_strcontains(string, needle.data, __dbc_strlen(string), needle.len);
}
bool dbc_strcontainsStrToC(const str* string, const char* needle) {
    if (!string || !needle) { return false; }
    return __dbc_strcontains(string->data, needle, string->len, __dbc_strlen(needle));
}
bool dbc_strcontainsStrToStr(const str* string, const str* needle) {
    if (!string || !needle) { return false; }
    return __dbc_strcontains(string->data, needle->data, string->len, needle->len);
}
bool dbc_strcontainsStrToStrbuf(const str* string, const strbuf* needle) {
    if (!string || !needle) { return false; }
    return __dbc_strcontains(string->data, needle->data, string->len, needle->buflen - needle->bufavail);
}
bool dbc_strcontainsStrToStrviewPtr(const str* string, const strview* needle) {
    if (!string || !needle) { return false; }
    if (needle->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)needle); }
    return __dbc_strcontains(string->data, needle->data, string->len, needle->len);
}
bool dbc_strcontainsStrToStrview(const str* string, strview needle) {
    if (!string) { return false; }
    return __dbc_strcontains(string->data, needle.data, string->len, needle.len);
}
bool dbc_strcontainsStrbufToC(const strbuf* string, const char* needle) {
    if (!string || !needle) { return false; }
    return __dbc_strcontains(string->data, needle, string->buflen - string->bufavail, __dbc_strlen(needle));
}
bool dbc_strcontainsStrbufToStr(const strbuf* string, const str* needle) {
    if (!string || !needle) { return false; }
    return __dbc_strcontains(string->data, needle->data, string->buflen - string->bufavail, needle->len);
}
bool dbc_strcontainsStrbufToStrbuf(const strbuf* string, const strbuf* needle) {
    if (!string || !needle) { return false; }
    return __dbc_strcontains(string->data, needle->data, string->buflen - string->bufavail, needle->buflen - needle->bufavail);
}
bool dbc_strcontainsStrbufToStrviewPtr(const strbuf* string, const strview* needle) {
    if (!string || !needle) { return false; }
    if (needle->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)needle); }
    return __dbc_strcontains(string->data, needle->data, string->buflen - string->bufavail, needle->len);
}
bool dbc_strcontainsStrbufToStrview(const strbuf* string, strview needle) {
    if (!string) { return false; }
    return __dbc_strcontains(string->data, needle.data, string->buflen - string->bufavail, needle.len);
}
bool dbc_strcontainsStrviewPtrToC(const strview* string, const char* needle) {
    if (!string || !needle) { return false; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    return __dbc_strcontains(string->data, needle, string->len, __dbc_strlen(needle));
}
bool dbc_strcontainsStrviewPtrToStr(const strview* string, const str* needle) {
    if (!string || !needle) { return false; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    return __dbc_strcontains(string->data, needle->data, string->len, needle->len);
}
bool dbc_strcontainsStrviewPtrToStrbuf(const strview* string, const strbuf* needle) {
    if (!string || !needle) { return false; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    return __dbc_strcontains(string->data, needle->data, string->len, needle->buflen - needle->bufavail);
}
bool dbc_strcontainsStrviewPtrToStrviewPtr(const strview* string, const strview* needle) {
    if (!string || !needle) { return false; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    if (needle->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)needle); }
    return __dbc_strcontains(string->data, needle->data, string->len, needle->len);
}
bool dbc_strcontainsStrviewPtrToStrview(const strview* string, strview needle) {
    if (!string) { return false; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    return __dbc_strcontains(string->data, needle.data, string->len, needle.len);
}
bool dbc_strcontainsStrviewToC(strview string, const char* needle) {
    if (!needle) { return false; }
    return __dbc_strcontains(string.data, needle, string.len, __dbc_strlen(needle));
}
bool dbc_strcontainsStrviewToStr(strview string, const str* needle) {
    if (!needle) { return false; }
    return __dbc_strcontains(string.data, needle->data, string.len, needle->len);
}
bool dbc_strcontainsStrviewToStrbuf(strview string, const strbuf* needle) {
    if (!needle) { return false; }
    return __dbc_strcontains(string.data, needle->data, string.len, needle->buflen - needle->bufavail);
}
bool dbc_strcontainsStrviewToStrviewPtr(strview string, const strview* needle) {
    if (!needle) { return false; }
    if (needle->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)needle); }
    return __dbc_strcontains(string.data, needle->data, string.len, needle->len);
}
bool dbc_strcontainsStrviewToStrview(strview string, strview needle) {
    return __dbc_strcontains(string.data, needle.data, string.len, needle.len);
}
//[[[END]]]

//[[[STRFIND]]]
ssize_t dbc_strfindCToC(const char* string, const char* needle) {
    if (!string || !needle) { return false; }
    return __dbc_strfind(string, needle, __dbc_strlen(string), __dbc_strlen(needle));
}
ssize_t dbc_strfindCToStr(const char* string, const str* needle) {
    if (!string || !needle) { return false; }
    return __dbc_strfind(string, needle->data, __dbc_strlen(string), needle->len);
}
ssize_t dbc_strfindCToStrbuf(const char* string, const strbuf* needle) {
    if (!string || !needle) { return false; }
    return __dbc_strfind(string, needle->data, __dbc_strlen(string), needle->buflen - needle->bufavail);
}
ssize_t dbc_strfindCToStrviewPtr(const char* string, const strview* needle) {
    if (!string || !needle) { return false; }
    if (needle->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)needle); }
    return __dbc_strfind(string, needle->data, __dbc_strlen(string), needle->len);
}
ssize_t dbc_strfindCToStrview(const char* string, strview needle) {
    if (!string) { return false; }
    return __dbc_strfind(string, needle.data, __dbc_strlen(string), needle.len);
}
ssize_t dbc_strfindStrToC(const str* string, const char* needle) {
    if (!string || !needle) { return false; }
    return __dbc_strfind(string->data, needle, string->len, __dbc_strlen(needle));
}
ssize_t dbc_strfindStrToStr(const str* string, const str* needle) {
    if (!string || !needle) { return false; }
    return __dbc_strfind(string->data, needle->data, string->len, needle->len);
}
ssize_t dbc_strfindStrToStrbuf(const str* string, const strbuf* needle) {
    if (!string || !needle) { return false; }
    return __dbc_strfind(string->data, needle->data, string->len, needle->buflen - needle->bufavail);
}
ssize_t dbc_strfindStrToStrviewPtr(const str* string, const strview* needle) {
    if (!string || !needle) { return false; }
    if (needle->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)needle); }
    return __dbc_strfind(string->data, needle->data, string->len, needle->len);
}
ssize_t dbc_strfindStrToStrview(const str* string, strview needle) {
    if (!string) { return false; }
    return __dbc_strfind(string->data, needle.data, string->len, needle.len);
}
ssize_t dbc_strfindStrbufToC(const strbuf* string, const char* needle) {
    if (!string || !needle) { return false; }
    return __dbc_strfind(string->data, needle, string->buflen - string->bufavail, __dbc_strlen(needle));
}
ssize_t dbc_strfindStrbufToStr(const strbuf* string, const str* needle) {
    if (!string || !needle) { return false; }
    return __dbc_strfind(string->data, needle->data, string->buflen - string->bufavail, needle->len);
}
ssize_t dbc_strfindStrbufToStrbuf(const strbuf* string, const strbuf* needle) {
    if (!string || !needle) { return false; }
    return __dbc_strfind(string->data, needle->data, string->buflen - string->bufavail, needle->buflen - needle->bufavail);
}
ssize_t dbc_strfindStrbufToStrviewPtr(const strbuf* string, const strview* needle) {
    if (!string || !needle) { return false; }
    if (needle->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)needle); }
    return __dbc_strfind(string->data, needle->data, string->buflen - string->bufavail, needle->len);
}
ssize_t dbc_strfindStrbufToStrview(const strbuf* string, strview needle) {
    if (!string) { return false; }
    return __dbc_strfind(string->data, needle.data, string->buflen - string->bufavail, needle.len);
}
ssize_t dbc_strfindStrviewPtrToC(const strview* string, const char* needle) {
    if (!string || !needle) { return false; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    return __dbc_strfind(string->data, needle, string->len, __dbc_strlen(needle));
}
ssize_t dbc_strfindStrviewPtrToStr(const strview* string, const str* needle) {
    if (!string || !needle) { return false; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    return __dbc_strfind(string->data, needle->data, string->len, needle->len);
}
ssize_t dbc_strfindStrviewPtrToStrbuf(const strview* string, const strbuf* needle) {
    if (!string || !needle) { return false; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    return __dbc_strfind(string->data, needle->data, string->len, needle->buflen - needle->bufavail);
}
ssize_t dbc_strfindStrviewPtrToStrviewPtr(const strview* string, const strview* needle) {
    if (!string || !needle) { return false; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    if (needle->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)needle); }
    return __dbc_strfind(string->data, needle->data, string->len, needle->len);
}
ssize_t dbc_strfindStrviewPtrToStrview(const strview* string, strview needle) {
    if (!string) { return false; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    return __dbc_strfind(string->data, needle.data, string->len, needle.len);
}
ssize_t dbc_strfindStrviewToC(strview string, const char* needle) {
    if (!needle) { return false; }
    return __dbc_strfind(string.data, needle, string.len, __dbc_strlen(needle));
}
ssize_t dbc_strfindStrviewToStr(strview string, const str* needle) {
    if (!needle) { return false; }
    return __dbc_strfind(string.data, needle->data, string.len, needle->len);
}
ssize_t dbc_strfindStrviewToStrbuf(strview string, const strbuf* needle) {
    if (!needle) { return false; }
    return __dbc_strfind(string.data, needle->data, string.len, needle->buflen - needle->bufavail);
}
ssize_t dbc_strfindStrviewToStrviewPtr(strview string, const strview* needle) {
    if (!needle) { return false; }
    if (needle->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)needle); }
    return __dbc_strfind(string.data, needle->data, string.len, needle->len);
}
ssize_t dbc_strfindStrviewToStrview(strview string, strview needle) {
    return __dbc_strfind(string.data, needle.data, string.len, needle.len);
}
//[[[END]]]

//[[[STRFINDNEXT]]]
ssize_t dbc_strfindNextCToC(const char* string, const char* needle, ssize_t prev) {
    if (!string || !needle) { return false; }
    return __dbc_strfindnext(string, needle, __dbc_strlen(string), __dbc_strlen(needle), prev);
}
ssize_t dbc_strfindNextCToStr(const char* string, const str* needle, ssize_t prev) {
    if (!string || !needle) { return false; }
    return __dbc_strfindnext(string, needle->data, __dbc_strlen(string), needle->len, prev);
}
ssize_t dbc_strfindNextCToStrbuf(const char* string, const strbuf* needle, ssize_t prev) {
    if (!string || !needle) { return false; }
    return __dbc_strfindnext(string, needle->data, __dbc_strlen(string), needle->buflen - needle->bufavail, prev);
}
ssize_t dbc_strfindNextCToStrviewPtr(const char* string, const strview* needle, ssize_t prev) {
    if (!string || !needle) { return false; }
    if (needle->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)needle); }
    return __dbc_strfindnext(string, needle->data, __dbc_strlen(string), needle->len, prev);
}
ssize_t dbc_strfindNextCToStrview(const char* string, strview needle, ssize_t prev) {
    if (!string) { return false; }
    return __dbc_strfindnext(string, needle.data, __dbc_strlen(string), needle.len, prev);
}
ssize_t dbc_strfindNextStrToC(const str* string, const char* needle, ssize_t prev) {
    if (!string || !needle) { return false; }
    return __dbc_strfindnext(string->data, needle, string->len, __dbc_strlen(needle), prev);
}
ssize_t dbc_strfindNextStrToStr(const str* string, const str* needle, ssize_t prev) {
    if (!string || !needle) { return false; }
    return __dbc_strfindnext(string->data, needle->data, string->len, needle->len, prev);
}
ssize_t dbc_strfindNextStrToStrbuf(const str* string, const strbuf* needle, ssize_t prev) {
    if (!string || !needle) { return false; }
    return __dbc_strfindnext(string->data, needle->data, string->len, needle->buflen - needle->bufavail, prev);
}
ssize_t dbc_strfindNextStrToStrviewPtr(const str* string, const strview* needle, ssize_t prev) {
    if (!string || !needle) { return false; }
    if (needle->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)needle); }
    return __dbc_strfindnext(string->data, needle->data, string->len, needle->len, prev);
}
ssize_t dbc_strfindNextStrToStrview(const str* string, strview needle, ssize_t prev) {
    if (!string) { return false; }
    return __dbc_strfindnext(string->data, needle.data, string->len, needle.len, prev);
}
ssize_t dbc_strfindNextStrbufToC(const strbuf* string, const char* needle, ssize_t prev) {
    if (!string || !needle) { return false; }
    return __dbc_strfindnext(string->data, needle, string->buflen - string->bufavail, __dbc_strlen(needle), prev);
}
ssize_t dbc_strfindNextStrbufToStr(const strbuf* string, const str* needle, ssize_t prev) {
    if (!string || !needle) { return false; }
    return __dbc_strfindnext(string->data, needle->data, string->buflen - string->bufavail, needle->len, prev);
}
ssize_t dbc_strfindNextStrbufToStrbuf(const strbuf* string, const strbuf* needle, ssize_t prev) {
    if (!string || !needle) { return false; }
    return __dbc_strfindnext(string->data, needle->data, string->buflen - string->bufavail, needle->buflen - needle->bufavail, prev);
}
ssize_t dbc_strfindNextStrbufToStrviewPtr(const strbuf* string, const strview* needle, ssize_t prev) {
    if (!string || !needle) { return false; }
    if (needle->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)needle); }
    return __dbc_strfindnext(string->data, needle->data, string->buflen - string->bufavail, needle->len, prev);
}
ssize_t dbc_strfindNextStrbufToStrview(const strbuf* string, strview needle, ssize_t prev) {
    if (!string) { return false; }
    return __dbc_strfindnext(string->data, needle.data, string->buflen - string->bufavail, needle.len, prev);
}
ssize_t dbc_strfindNextStrviewPtrToC(const strview* string, const char* needle, ssize_t prev) {
    if (!string || !needle) { return false; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    return __dbc_strfindnext(string->data, needle, string->len, __dbc_strlen(needle), prev);
}
ssize_t dbc_strfindNextStrviewPtrToStr(const strview* string, const str* needle, ssize_t prev) {
    if (!string || !needle) { return false; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    return __dbc_strfindnext(string->data, needle->data, string->len, needle->len, prev);
}
ssize_t dbc_strfindNextStrviewPtrToStrbuf(const strview* string, const strbuf* needle, ssize_t prev) {
    if (!string || !needle) { return false; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    return __dbc_strfindnext(string->data, needle->data, string->len, needle->buflen - needle->bufavail, prev);
}
ssize_t dbc_strfindNextStrviewPtrToStrviewPtr(const strview* string, const strview* needle, ssize_t prev) {
    if (!string || !needle) { return false; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    if (needle->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)needle); }
    return __dbc_strfindnext(string->data, needle->data, string->len, needle->len, prev);
}
ssize_t dbc_strfindNextStrviewPtrToStrview(const strview* string, strview needle, ssize_t prev) {
    if (!string) { return false; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    return __dbc_strfindnext(string->data, needle.data, string->len, needle.len, prev);
}
ssize_t dbc_strfindNextStrviewToC(strview string, const char* needle, ssize_t prev) {
    if (!needle) { return false; }
    return __dbc_strfindnext(string.data, needle, string.len, __dbc_strlen(needle), prev);
}
ssize_t dbc_strfindNextStrviewToStr(strview string, const str* needle, ssize_t prev) {
    if (!needle) { return false; }
    return __dbc_strfindnext(string.data, needle->data, string.len, needle->len, prev);
}
ssize_t dbc_strfindNextStrviewToStrbuf(strview string, const strbuf* needle, ssize_t prev) {
    if (!needle) { return false; }
    return __dbc_strfindnext(string.data, needle->data, string.len, needle->buflen - needle->bufavail, prev);
}
ssize_t dbc_strfindNextStrviewToStrviewPtr(strview string, const strview* needle, ssize_t prev) {
    if (!needle) { return false; }
    if (needle->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)needle); }
    return __dbc_strfindnext(string.data, needle->data, string.len, needle->len, prev);
}
ssize_t dbc_strfindNextStrviewToStrview(strview string, strview needle, ssize_t prev) {
    return __dbc_strfindnext(string.data, needle.data, string.len, needle.len, prev);
}
//[[[END]]]

//[[[STRTOK]]]
strtoken dbc_strtokCToC(const char* string, const char* delimiter) {
    if (!string || !delimiter) { return (strtoken){0}; }
    return __dbc_strtok(string, delimiter, __dbc_strlen(string), __dbc_strlen(delimiter));
}
strtoken dbc_strtokCToStr(const char* string, const str* delimiter) {
    if (!string || !delimiter) { return (strtoken){0}; }
    return __dbc_strtok(string, delimiter->data, __dbc_strlen(string), delimiter->len);
}
strtoken dbc_strtokCToStrbuf(const char* string, const strbuf* delimiter) {
    if (!string || !delimiter) { return (strtoken){0}; }
    return __dbc_strtok(string, delimiter->data, __dbc_strlen(string), delimiter->buflen - delimiter->bufavail);
}
strtoken dbc_strtokCToStrviewPtr(const char* string, const strview* delimiter) {
    if (!string || !delimiter) { return (strtoken){0}; }
    if (delimiter->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)delimiter); }
    return __dbc_strtok(string, delimiter->data, __dbc_strlen(string), delimiter->len);
}
strtoken dbc_strtokCToStrview(const char* string, strview delimiter) {
    if (!string) { return (strtoken){0}; }
    return __dbc_strtok(string, delimiter.data, __dbc_strlen(string), delimiter.len);
}
strtoken dbc_strtokStrToC(const str* string, const char* delimiter) {
    if (!string || !delimiter) { return (strtoken){0}; }
    return __dbc_strtok(string->data, delimiter, string->len, __dbc_strlen(delimiter));
}
strtoken dbc_strtokStrToStr(const str* string, const str* delimiter) {
    if (!string || !delimiter) { return (strtoken){0}; }
    return __dbc_strtok(string->data, delimiter->data, string->len, delimiter->len);
}
strtoken dbc_strtokStrToStrbuf(const str* string, const strbuf* delimiter) {
    if (!string || !delimiter) { return (strtoken){0}; }
    return __dbc_strtok(string->data, delimiter->data, string->len, delimiter->buflen - delimiter->bufavail);
}
strtoken dbc_strtokStrToStrviewPtr(const str* string, const strview* delimiter) {
    if (!string || !delimiter) { return (strtoken){0}; }
    if (delimiter->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)delimiter); }
    return __dbc_strtok(string->data, delimiter->data, string->len, delimiter->len);
}
strtoken dbc_strtokStrToStrview(const str* string, strview delimiter) {
    if (!string) { return (strtoken){0}; }
    return __dbc_strtok(string->data, delimiter.data, string->len, delimiter.len);
}
strtoken dbc_strtokStrbufToC(const strbuf* string, const char* delimiter) {
    if (!string || !delimiter) { return (strtoken){0}; }
    return __dbc_strtok(string->data, delimiter, string->buflen - string->bufavail, __dbc_strlen(delimiter));
}
strtoken dbc_strtokStrbufToStr(const strbuf* string, const str* delimiter) {
    if (!string || !delimiter) { return (strtoken){0}; }
    return __dbc_strtok(string->data, delimiter->data, string->buflen - string->bufavail, delimiter->len);
}
strtoken dbc_strtokStrbufToStrbuf(const strbuf* string, const strbuf* delimiter) {
    if (!string || !delimiter) { return (strtoken){0}; }
    return __dbc_strtok(string->data, delimiter->data, string->buflen - string->bufavail, delimiter->buflen - delimiter->bufavail);
}
strtoken dbc_strtokStrbufToStrviewPtr(const strbuf* string, const strview* delimiter) {
    if (!string || !delimiter) { return (strtoken){0}; }
    if (delimiter->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)delimiter); }
    return __dbc_strtok(string->data, delimiter->data, string->buflen - string->bufavail, delimiter->len);
}
strtoken dbc_strtokStrbufToStrview(const strbuf* string, strview delimiter) {
    if (!string) { return (strtoken){0}; }
    return __dbc_strtok(string->data, delimiter.data, string->buflen - string->bufavail, delimiter.len);
}
strtoken dbc_strtokStrviewPtrToC(const strview* string, const char* delimiter) {
    if (!string || !delimiter) { return (strtoken){0}; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    return __dbc_strtok(string->data, delimiter, string->len, __dbc_strlen(delimiter));
}
strtoken dbc_strtokStrviewPtrToStr(const strview* string, const str* delimiter) {
    if (!string || !delimiter) { return (strtoken){0}; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    return __dbc_strtok(string->data, delimiter->data, string->len, delimiter->len);
}
strtoken dbc_strtokStrviewPtrToStrbuf(const strview* string, const strbuf* delimiter) {
    if (!string || !delimiter) { return (strtoken){0}; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    return __dbc_strtok(string->data, delimiter->data, string->len, delimiter->buflen - delimiter->bufavail);
}
strtoken dbc_strtokStrviewPtrToStrviewPtr(const strview* string, const strview* delimiter) {
    if (!string || !delimiter) { return (strtoken){0}; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    if (delimiter->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)delimiter); }
    return __dbc_strtok(string->data, delimiter->data, string->len, delimiter->len);
}
strtoken dbc_strtokStrviewPtrToStrview(const strview* string, strview delimiter) {
    if (!string) { return (strtoken){0}; }
    if (string->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)string); }
    return __dbc_strtok(string->data, delimiter.data, string->len, delimiter.len);
}
strtoken dbc_strtokStrviewToC(strview string, const char* delimiter) {
    if (!delimiter) { return (strtoken){0}; }
    return __dbc_strtok(string.data, delimiter, string.len, __dbc_strlen(delimiter));
}
strtoken dbc_strtokStrviewToStr(strview string, const str* delimiter) {
    if (!delimiter) { return (strtoken){0}; }
    return __dbc_strtok(string.data, delimiter->data, string.len, delimiter->len);
}
strtoken dbc_strtokStrviewToStrbuf(strview string, const strbuf* delimiter) {
    if (!delimiter) { return (strtoken){0}; }
    return __dbc_strtok(string.data, delimiter->data, string.len, delimiter->buflen - delimiter->bufavail);
}
strtoken dbc_strtokStrviewToStrviewPtr(strview string, const strview* delimiter) {
    if (!delimiter) { return (strtoken){0}; }
    if (delimiter->flags & DBC_STRFLAG_LAZY_UNICODE) { __dbc_lazyEvalUnicodeStrviewPtr((strview*)delimiter); }
    return __dbc_strtok(string.data, delimiter->data, string.len, delimiter->len);
}
strtoken dbc_strtokStrviewToStrview(strview string, strview delimiter) {
    return __dbc_strtok(string.data, delimiter.data, string.len, delimiter.len);
}
//[[[END]]]

//[[[STRTOKNEXT]]]
strtoken dbc_strtokNextC(const char* delimiter, const strtoken* prev) {
    if (!delimiter) { return (strtoken){0}; }
    return __dbc_strokNext(delimiter, __dbc_strlen(delimiter), prev);
}
strtoken dbc_strtokNextStr(const str* delimiter, const strtoken* prev) {
    if (!delimiter) { return (strtoken){0}; }
    return __dbc_strokNext(delimiter->data, delimiter->len, prev);
}
strtoken dbc_strtokNextStrbuf(const strbuf* delimiter, const strtoken* prev) {
    if (!delimiter) { return (strtoken){0}; }
    return __dbc_strokNext(delimiter->data, delimiter->buflen - delimiter->bufavail, prev);
}
strtoken dbc_strtokNextStrviewPtr(const strview* delimiter, const strtoken* prev) {
    if (!delimiter) { return (strtoken){0}; }
    return __dbc_strokNext(delimiter->data, delimiter->len, prev);
}
strtoken dbc_strtokNextStrview(strview delimiter, const strtoken* prev) {
    return __dbc_strokNext(delimiter.data, delimiter.len, prev);
}
//[[[END]]]
