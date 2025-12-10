#include "dbc/core/log.h"
#include "dbc/core/debug.h"
#include "dbc/core/string.h"
#include "dbc/core/core.h"
#include "dbc/math/hash.h"
#include "dbc/math/math.h"
#include "dbc/system/os.h"
#include "dbc/math/linalg.h"
#include "dbc/math/float.h"
#include "dbc/system/file.h"


CPPGUARD

#define DBC_PRINT_BUF_SIZE 4096

typedef struct DBCStdoutPrintBuffer DBCStdoutPrintBuffer;
typedef struct DBCStringPrintBuffer DBCStringPrintBuffer;
typedef struct DBCStrbufPrintBuffer DBCStrbufPrintBuffer;

struct DBCStdoutPrintBuffer {
    void (*pushChar)(DBCPrintBuffer* buffer, char chara);
    void (*pushCstr)(DBCPrintBuffer* buffer, const char* text, size_t len);
    void (*flush)(DBCPrintBuffer* buffer);
    char buffer[DBC_PRINT_BUF_SIZE];
    size_t index;
};

struct DBCStringPrintBuffer {
    void (*pushChar)(DBCPrintBuffer* buffer, char chara);
    void (*pushCstr)(DBCPrintBuffer* buffer, const char* text, size_t len);
    void (*flush)(DBCPrintBuffer* buffer);
    char* buf;
    size_t index;
    size_t bufsize;
};

struct DBCStrbufPrintBuffer {
    void (*pushChar)(DBCPrintBuffer* buffer, char chara);
    void (*pushCstr)(DBCPrintBuffer* buffer, const char* text, size_t len);
    void (*flush)(DBCPrintBuffer* buffer);
    strbuf* buffer;
    ErrorCode code;
};


static void dbc_bufferStdoutPushChar(DBCPrintBuffer* buf, char chara) {
    DBCStdoutPrintBuffer* buffer = (DBCStdoutPrintBuffer*)buf;

    if (buffer->index >= DBC_PRINT_BUF_SIZE - 1) {
        buffer->flush(buf);
    }

    buffer->buffer[buffer->index] = chara;
    buffer->index++;
}

static void dbc_bufferStdoutPushCstr(DBCPrintBuffer* buf, const char* str, size_t len) {
    DBCStdoutPrintBuffer* buffer = (DBCStdoutPrintBuffer*)buf;

    if (len >= DBC_PRINT_BUF_SIZE) {
        buffer->flush(buf);
        dbc_stdoutWrite(str, len);
    }
    else if (len > (DBC_PRINT_BUF_SIZE - buffer->index)) {
        buffer->flush(buf);
        memcpy(buffer->buffer, str, len);
        buffer->index = len;
    }
    else {
        memcpy(buffer->buffer + buffer->index, str, len);
        buffer->index += len;
    }
}

static void dbc_bufferStdoutFlush(DBCPrintBuffer* buf) {
    DBCStdoutPrintBuffer* buffer = (DBCStdoutPrintBuffer*)buf;

    if (buffer->index > 0) {
        dbc_stdoutWrite(buffer->buffer, buffer->index);
        buffer->index = 0;
    }
}

static void dbc_bufferStringPushChar(DBCPrintBuffer* buf, char chara) {
    DBCStringPrintBuffer* buffer = (DBCStringPrintBuffer*)buf;
    if (buffer->bufsize - buffer->index > 0) {
        buffer->buf[buffer->index] = chara;
        buffer->index++;
    }
}

static void dbc_bufferStringPushCstr(DBCPrintBuffer* buf, const char* str, size_t len) {
    DBCStringPrintBuffer* buffer = (DBCStringPrintBuffer*)buf;

    size_t toCopy = MIN(len, buffer->bufsize - buffer->index);

    char* dest = buffer->buf + buffer->index;
    strncpy(dest, str, toCopy);
    buffer->index += toCopy;
}

static void dbc_bufferStringFlush(DBCPrintBuffer* buffer) {
    // no op
}

static void dbc_bufferStrbufPushChar(DBCPrintBuffer* buf, char chara) {
    DBCStrbufPrintBuffer* buffer = (DBCStrbufPrintBuffer*)buf;
    buffer->code = dbc_strbufAppend(buffer->buffer, chara);
}

static void dbc_bufferStrbufPushCstr(DBCPrintBuffer* buf, const char* str, size_t len) {
    DBCStrbufPrintBuffer* buffer = (DBCStrbufPrintBuffer*)buf;
    buffer->code = dbc_strbufAppendData(buffer->buffer, str, len);
}

static void dbc_bufferStrbufFlush(DBCPrintBuffer* buf) { /* no op */ }

static DBCStdoutPrintBuffer dbc_bufferStdout(void) {
    return (DBCStdoutPrintBuffer){
        .buffer = {0},
        .index = 0,
        .pushChar = dbc_bufferStdoutPushChar,
        .pushCstr = dbc_bufferStdoutPushCstr,
        .flush = dbc_bufferStdoutFlush
    };
}

static DBCStringPrintBuffer dbc_bufferUser(char* buf, size_t len) {
    return (DBCStringPrintBuffer){
        .buf = buf,
        .bufsize = len,
        .index = 0,
        .pushChar = dbc_bufferStringPushChar,
        .pushCstr = dbc_bufferStringPushCstr,
        .flush = dbc_bufferStringFlush
    };
}

static DBCStrbufPrintBuffer dbc_bufferStrbuf(strbuf* buffer) {
    return (DBCStrbufPrintBuffer){
        .buffer = buffer,
        .flush = dbc_bufferStrbufFlush,
        .pushChar = dbc_bufferStrbufPushChar,
        .pushCstr = dbc_bufferStrbufPushCstr
    };
}







typedef struct {
    char tag[DBC_MAX_TAG_LENGTH + 1];
    DBCPrettyPrinter printer;
} DBCTagNode;

static DBCTagNode tagnodes[DBC_MAX_PRINT_TYPES];



static void dbc_printBool(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    bool val = (bool)va_arg(*arg, int);

    if (val) {
        buffer->pushCstr(buffer, "true", 4);
    }
    else {
        buffer->pushCstr(buffer, "false", 5);
    }
}

static char hexDigit(int val) {
    return (char)((val < 10) ? ('0' + val) : ('A' + (val - 10)));
}

static void dbc_printPointer(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    void* ptr = va_arg(*arg, void*);

    if (ptr) {
        uint64_t numeric = (uint64_t)ptr;

        buffer->pushCstr(buffer, "0x", 2);

        size_t size = sizeof(void*) * 2;

        for(uint8_t i = 0; i < size; i++) {
            uint64_t shiftAmt = (size - 1 - i) * 4;
            buffer->pushChar(buffer, hexDigit((numeric >> shiftAmt) & 0xF));
        }
    }
    else {
        buffer->pushCstr(buffer, "(nullptr)", 9);
    }
}

static void dbc_printCstring(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    const char* string = va_arg(*arg, const char*);

    if (string) {
        if (dbc_strequalCToC(mod, "esc")) {
            while (*string) {
                char escaped[8];
                size_t len = dbc_escapeUnprintable(*string, escaped);
                buffer->pushCstr(buffer, escaped, len);
                string++;
            }
        }
        else {
            size_t len = dbc_strlenC(string);
            buffer->pushCstr(buffer, string, len);
        }
    }
    else {
        buffer->pushCstr(buffer, "(null)", 6);
    }
}

static void __dbc_printSigned(DBCPrintBuffer* buffer, void* ptr, size_t bytes, const char* mod) {
    int64_t data = 0;

    switch(bytes) {
        case 1: data = *(int8_t*)ptr; break;
        case 2: data = *(int16_t*)ptr; break;
        case 4: data = *(int32_t*)ptr; break;
        case 8: data = *(int64_t*)ptr; break;
        default: buffer->pushCstr(buffer, "Internal error", 14); return;
    }

    bool isNeg = false;
    if (data < 0) {
        isNeg = true;

        if (data == INT64_MIN) {
            buffer->pushCstr(buffer, "-9223372036854775808", 20);
            return;
        }

        data = -data;
    }

    char charbuf[64];
    size_t index = 0;


    strview m = dbc_strviewFromC(mod);
    if (dbc_strviewContains(&m, "x")) {

        const char chars[] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'};

        if (data == 0) {
            charbuf[index++] = '0';
            charbuf[index++] = '0';
        }
        else {
            while(data != 0) {
                charbuf[index++] = chars[data % 16];
                data /= 16;
            }
        }

        charbuf[index++] = 'x';
        charbuf[index++] = '0';
    }
    else {
        if (data == 0) {
            charbuf[index++] = '0';
        }
        else {
            while(data != 0) {
                charbuf[index++] = '0' + (data % 10);
                data /= 10;
            }
        }
    }

    if (isNeg) {
        charbuf[index] = '-';
        index++;
    }

    for(int_fast8_t i = index - 1; i >= 0; i--) {
        buffer->pushChar(buffer, charbuf[i]);
    }
}

static void __dbc_printUnsigned(DBCPrintBuffer* buffer, void* ptr, size_t bytes, const char* mod) {
    uint64_t data;

    switch(bytes) {
        case 1: data = *(uint8_t*)ptr; break;
        case 2: data = *(uint16_t*)ptr; break;
        case 4: data = *(uint32_t*)ptr; break;
        case 8: data = *(uint64_t*)ptr; break;
        default: buffer->pushCstr(buffer, "Internal error", 14); return;
    }

    char charbuf[64];
    size_t index = 0;

    
    strview m = dbc_strviewFromC(mod);
    if (dbc_strviewContains(&m, "x")) {
        const char chars[] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'};

        if (data == 0) {
            charbuf[index++] = '0';
            charbuf[index++] = '0';
        }
        else {
            while(data != 0) {
                charbuf[index++] = chars[data % 16];
                data /= 16;
            }
        }

        charbuf[index++] = 'x';
        charbuf[index++] = '0';
    }
    else if (dbc_strviewContains(&m, "b")) {
        for(size_t i = 0; i < bytes * 8; i++) {
            charbuf[index++] = data & 1 ? '1' : '0';
            data >>= 1;
        }

        charbuf[index++] = 'b';
        charbuf[index++] = '0';
    }
    else {
        if (data == 0) {
            charbuf[index++] = '0';
        }
        else {
            while(data != 0) {
                charbuf[index++] = '0' + (data % 10);
                data /= 10;
            }
        }
    }


    for(int_fast8_t i = index - 1; i >= 0; i--) {
        buffer->pushChar(buffer, charbuf[i]);
    }
} 

static void dbc_printInt8(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    int8_t val = (int8_t)va_arg(*arg, int);
    __dbc_printSigned(buffer, &val, sizeof(val), mod);
}


static void dbc_printUint8(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    uint8_t val = (uint8_t)va_arg(*arg, int);
    __dbc_printUnsigned(buffer, &val, sizeof(val), mod);
}

static void dbc_printInt16(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    int16_t val = (int16_t)va_arg(*arg, int);
    __dbc_printSigned(buffer, &val, sizeof(val), mod);
}


static void dbc_printUint16(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    uint16_t val = (uint16_t)va_arg(*arg, int);
    __dbc_printUnsigned(buffer, &val, sizeof(val), mod);
}

static void dbc_printInt32(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    int32_t val = va_arg(*arg, int32_t);
    __dbc_printSigned(buffer, &val, sizeof(val), mod);
}


static void dbc_printUint32(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    uint32_t val = va_arg(*arg, uint32_t);
    __dbc_printUnsigned(buffer, &val, sizeof(val), mod);
}

static void dbc_printInt64(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    int64_t val = va_arg(*arg, int64_t);
    __dbc_printSigned(buffer, &val, sizeof(val), mod);
}


static void dbc_printUint64(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    uint64_t val = va_arg(*arg, uint64_t);
    __dbc_printUnsigned(buffer, &val, sizeof(val), mod);
}

static void dbc_printStr(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    str* string = va_arg(*arg, str*);

    if (string) {
        buffer->pushCstr(buffer, string->data, string->len);
    }
    else {
        buffer->pushCstr(buffer, "(null)", 6);
    }
}

static void dbc_printStrview(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    strview string = va_arg(*arg, strview);
    buffer->pushCstr(buffer, string.data, string.len);
}

static void dbc_printStrviewPtr(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    strview* string = va_arg(*arg, strview*);
    buffer->pushCstr(buffer, string->data, dbc_strlenStrviewPtr(string));
}

static void dbc_printStrbuf(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    strbuf* string = va_arg(*arg, strbuf*);

    if (string) {
        buffer->pushCstr(buffer, string->data, dbc_strlenStrbuf(string));
    }
    else {
        buffer->pushCstr(buffer, "(null)", 6);
    }
}

static void dbc_printCode(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    ErrorCode code = va_arg(*arg, ErrorCode);
    const char* codename = dbc_errName(code);
    buffer->pushCstr(buffer, codename, dbc_strlenC(codename));
}

static void dbc_printCharLiteral(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    char chara = (char)va_arg(*arg, int);

    const char* controlTable[] = {
        "\\0", "SOH", "STX", "ETX", "EOT", "ENQ", "ACK", "\\a", "\\b", "\\t", 
        "\\n", "\\v", "\\f", "\\r", "SO", "SI", "DLE", "DC1", "DC2", "DC3", 
        "DC4", "NAK", "SYN", "ETB", "CAN", "EM", "SUB", "\\e", "FS", "GS", "RS", 
        "US"
    };

    if (chara >= 0 && chara <= 31) {
        if (dbc_strequalCToC(mod, "nofmt")) {
            buffer->pushChar(buffer, chara);
        }
        else {
            size_t len = dbc_strlenC(controlTable[chara]);
            buffer->pushCstr(buffer, controlTable[chara], len);
        }
    }
    else if (chara == 127) {
        if (dbc_strequalCToC(mod, "nofmt")) {
            buffer->pushChar(buffer, chara);
        }
        else {
            buffer->pushCstr(buffer, "DEL", 3);
        }
    }
    else {
        buffer->pushChar(buffer, chara);
    }
}

static void dbc_printBytes(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    uint64_t bytes = va_arg(*arg, uint64_t);

    if (bytes == 0) {
        buffer->pushCstr(buffer, "0B", 2);
        return;
    }

    const char* const metricUnit[] = {
        "B", "KB", "MB", "GB", "TB", "PB", "EB"
    };

    const char* const compUnit[] = {
        "B", "KiB", "MiB", "GiB", "TiB", "PiB", "EiB"
    };

    bool useCompUnit = true;


    for(size_t i = 0; i < DBC_MAX_MODIFIER_LEN; i++) {
        if (mod[i] == '\0') { break;}
        else if (mod[i] == 'm' && mod[i + 1] != 'b') { useCompUnit = false; }
    }

    size_t unitSeperator = useCompUnit ? 1024 : 1000;
    size_t threshhold = (size_t)(unitSeperator * 1.8);

    uint64_t temp = bytes;
    uint64_t nextTemp = temp / unitSeperator;
    uint64_t scale = 1;
    uint64_t scaleRemainder = 0;

    size_t unitIndex = 0;
    while(nextTemp > 0 && unitIndex < sizeof(metricUnit) / sizeof(metricUnit[0]) - 1) {
        scale *= unitSeperator;
        scaleRemainder = temp % unitSeperator;
        temp = nextTemp;
        nextTemp = temp / unitSeperator;
        unitIndex++;
    }

    uint64_t decimal = scaleRemainder * 100 / unitSeperator;

    // Round based on third digit
    if ((scaleRemainder * 1000 / unitSeperator) % 10 >= 5) {
        decimal++;
        if (decimal >= 100) {
            decimal -= 100;
            temp++;
        }
    }

    char charbuf[32] = {0};
    int_fast8_t index = 0;

    while(temp != 0) {
        int64_t remainder = temp % 10;
        charbuf[index] = '0' + (int8_t)remainder;
        index++;
        temp /= 10;
    }

    for(int_fast8_t i = index - 1; i >= 0; i--) {
        buffer->pushChar(buffer, charbuf[i]);
    }


    if (decimal != 0) {
        buffer->pushChar(buffer, '.');

        index = 0;
        memset(charbuf, 0, sizeof(charbuf));

        while(decimal != 0) {
            int64_t remainder = decimal % 10;
            charbuf[index] = '0' + (int8_t)remainder;
            index++;
            decimal /= 10;
        }

        for(int_fast8_t i = index - 1; i >= 0; i--) {
            buffer->pushChar(buffer, charbuf[i]);
        }
    }


    buffer->pushCstr(buffer, 
        useCompUnit ? compUnit[unitIndex] : metricUnit[unitIndex],
        unitIndex == 0 ? 1 : (useCompUnit ? 3 : 2)
    );
    
}

static void dbc_printFloat(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    float val = (float)va_arg(*arg, double);

    union {
        float value;
        struct {
            uint32_t mantissa : 23;
            uint32_t exponent : 8;
            uint32_t sign : 1;
        } parts;
    } fc;

    fc.value = val;

    int32_t digits = 6;

    if (mod[0] != '\0') {
        digits = 0;

        for(size_t i = 0; i < DBC_MAX_MODIFIER_LEN; i++) {
            if (mod[i] == '\0') { break; }
            if (mod[i] == 'a') { digits = -1; break;}

            digits *= 10;
            digits += mod[i] - '0';
        }
    }

    if (fc.parts.exponent == 0xFF) {
        if (fc.parts.mantissa != 0) {
            buffer->pushCstr(buffer, "(nan)", 5);
        }
        else if (fc.parts.sign) {
            buffer->pushCstr(buffer, "-inf", 4);
        }
        else {
            buffer->pushCstr(buffer, "inf", 3);
        }
        
        return;
    }
    else if (fc.parts.exponent == 0) {
        if (val == 0.0f) {
            buffer->pushChar(buffer, '0');

            if (digits > 0) {
                buffer->pushChar(buffer, '.');

                for(int32_t i = 0; i < digits; i++) {
                    buffer->pushChar(buffer, '0');
                }
            }

        }
        else {
            buffer->pushCstr(buffer, "subnormal", 9);
        }

        return;
    }

    if (fc.parts.sign) {
        buffer->pushChar(buffer, '-');
        val = -val;
    }

    int32_t intPart = (int32_t)val;
    float floatPart = val - (float)intPart;

    dbc_printCompose(buffer, "int32_t", intPart);




    if (digits == -1 && floatPart != 0) { // print all the digits we can within a certain precision range
        buffer->pushChar(buffer, '.');

        floatPart *= 10;

        while(floatPart > 0.000001) {
            int32_t digit = (int32_t)floatPart;
            buffer->pushChar(buffer, '0' + digit);
            floatPart = (floatPart - digit) * 10;
        }
    }
    else if (digits > 0) {  // print N digits of the float
        buffer->pushChar(buffer, '.');

        floatPart += 0.5 / dbc_powd(10, digits);

        int32_t mult = dbc_powd(10, digits);
        int32_t floatDigits = (int32_t)(floatPart * mult);

        if (floatDigits == 0) {
            for(int32_t i = 0; i < digits; i++) {
                buffer->pushChar(buffer, '0');
            }
        }
        else if (floatDigits < dbc_powd(10, digits)) {
            int32_t thresh = dbc_powd(10, digits);

            dbc_printCompose(buffer, "int32_t", floatDigits);

            while(floatDigits > 0) {
                thresh /= 10;
                floatDigits /= 10;
            }

            while(thresh > 0) {
                buffer->pushChar(buffer, '0');
                thresh /= 10;
            }
        }
        else {
            dbc_printCompose(buffer, "int32_t", floatDigits);
        }
    }
}

static void dbc_printDouble(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    double val = va_arg(*arg, double);

    union {
        double value;
        struct {
            uint64_t mantissa : 53;
            uint32_t exponent : 11;
            uint32_t sign : 1;
        } parts;
    } dc = {0};

    dc.value = val;

    int32_t digits = 6;

    if (mod[0] != '\0') {
        digits = 0;

        for(size_t i = 0; i < DBC_MAX_MODIFIER_LEN; i++) {
            if (mod[i] == '\0') { break; }
            if (mod[i] == 'a') { digits = -1; break;}

            digits *= 10;
            digits += mod[i] - '0';
        }
    }

    if (dc.parts.exponent == 0x7FF) {
        if (dc.parts.mantissa != 0) {
            buffer->pushCstr(buffer, "(nan)", 5);
        }
        else if (dc.parts.sign) {
            buffer->pushCstr(buffer, "-inf", 4);
        }
        else {
            buffer->pushCstr(buffer, "inf", 3);
        }

        return;
    }
    else if (dc.parts.exponent == 0) {
        if (val == 0.0) {
            buffer->pushChar(buffer, '0');

            if (digits > 0) {
                buffer->pushChar(buffer, '.');

                for(int32_t i = 0; i < digits; i++) {
                    buffer->pushChar(buffer, '0');
                }
            }

        }
        else {
            buffer->pushCstr(buffer, "subnormal", 9);
        }

        return;
    }

    if (dc.parts.sign) {
        buffer->pushChar(buffer, '-');
        val = -val;
    }

    int64_t intPart = (int64_t)val;
    double floatPart = val - (double)intPart;

    dbc_printCompose(buffer, "int64_t", intPart);




    if (digits == -1 && floatPart != 0) { // print all the digits we can within a certain precision range
        buffer->pushChar(buffer, '.');

        floatPart *= 10;

        while(floatPart > 0.000001) {
            int64_t digit = (int64_t)floatPart;
            buffer->pushChar(buffer, '0' + digit);
            floatPart = (floatPart - digit) * 10;
        }
    }
    else if (digits > 0) {  // print N digits of the float
        buffer->pushChar(buffer, '.');

        floatPart += 0.5 / dbc_powd(10, digits);

        int64_t mult = dbc_powd(10, digits);
        int64_t floatDigits = (int64_t)(floatPart * mult);

        if (floatDigits == 0) {
            for(int64_t i = 0; i < digits; i++) {
                buffer->pushChar(buffer, '0');
            }
        }
        else if (floatDigits < dbc_powd(10, digits)) {
            int64_t thresh = dbc_powd(10, digits);

            dbc_printCompose(buffer, "int64_t", floatDigits);

            while(floatDigits > 0) {
                thresh /= 10;
                floatDigits /= 10;
            }

            while(thresh > 0) {
                buffer->pushChar(buffer, '0');
                thresh /= 10;
            }
        }
        else {
            dbc_printCompose(buffer, "int64_t", floatDigits);
        }
    }

}

static void dbc_printMat4(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    float* mat = va_arg(*arg, float*);
    
    buffer->pushChar(buffer, '\n');

    for(size_t col = 0; col < 4; col++) {
        for(size_t row = 0; row < 4; row++) {
            buffer->pushChar(buffer, '|');
            dbc_printCompose(buffer, "float", mat[row * 4 + col]);

            if (row == 3) {
                buffer->pushChar(buffer, '|');
            }
        }
        
        buffer->pushChar(buffer, '\n');
    }
}

static void dbc_printBacktrace(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    DBCBacktrace* trace = va_arg(*arg, DBCBacktrace*);
    if (!trace) {
        buffer->pushCstr(buffer, "Trace failed", 12);
    }
    else {
        for(ssize_t i = 0; i < trace->count; i++) {
            buffer->pushChar(buffer, '\n');
            if (trace->pointers[i]) {
                buffer->pushCstr(buffer, trace->pointers[i]->data, trace->pointers[i]->len);
            }
            else {
                buffer->pushCstr(buffer, "(null)", 6);
            }
        }
    }
}

#if DBC_OS_LINUX
#include "dbc/platform/linux/system/os.h"
static void dbc_printPageChain(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    void* first = va_arg(*arg, void*);
    void* cur = first;

    buffer->pushCstr(buffer, "Page chain:\n", 12);

    size_t loops = 0;

    while(cur) {
        DBCLinuxPageHeader* header = dbc_pageHeader(cur);
        buffer->pushCstr(buffer, "Page { address: ", 16);
        dbc_printCompose(buffer, "void*", header);
        buffer->pushCstr(buffer, ", count: ", 9);
        dbc_printCompose(buffer, "size_t", header->count);
        buffer->pushCstr(buffer, ", next: ", 8);
        dbc_printCompose(buffer, "void*", header->next);
        buffer->pushCstr(buffer, " }", 2);

        buffer->pushChar(buffer, '\n');

        cur = dbc_pageNext(cur);

        if (++loops > 100000) {
            DBC_ERROR("EMERGENCY PAGE LOOP BREAK");
            break;
        }
    }
}
#else
static void dbc_printPageChain(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    buffer->pushCstr(buffer, "Linux only feature\n", 19);
}
#endif

static void dbc_printIndent(DBCPrintBuffer* buffer, va_list* arg, const char* mod) {
    strview mview = dbc_strviewFromC(mod);

    const char* string = "    ";
    size_t stringLen = 4;
    uint32_t amount = va_arg(*arg, uint32_t);

    if (dbc_strviewContains(&mview, "t")) {
        string = "\t";
        stringLen = 1;
    }

    for(size_t i = 0; i < amount; i++) {
        buffer->pushCstr(buffer, string, stringLen);
    }
}

typedef struct {
    const char* tag;
    DBCPrettyPrinter printer;
} Printer;

static const Printer defaultPrinters[] = {
    { "backtrace*", dbc_printBacktrace },
    { "bool", dbc_printBool },
    { "void*", dbc_printPointer },
    { "char*", dbc_printCstring },
    { "char", dbc_printCharLiteral },
    { "int8_t", dbc_printInt8 },
    { "unsigned char", dbc_printUint8 },
    { "uint8_t", dbc_printUint8 },
    { "short", dbc_printInt16 },
    { "int16_t", dbc_printInt16 },
    { "unsigned short", dbc_printUint16 },
    { "uint16_t", dbc_printUint16 },
    { "int", dbc_printInt32 },
    { "int32_t", dbc_printInt32 },
    { "unsigned int", dbc_printUint32 },
    { "uint32_t", dbc_printUint32 },
    { "long", dbc_printInt64 },
    { "int64_t", dbc_printInt64 },
    { "unsigned long", dbc_printUint64 },
    { "uint64_t", dbc_printUint64 },
    { "str*", dbc_printStr },
    { "strview", dbc_printStrview },
    { "strview*", dbc_printStrviewPtr },
    { "strbuf*", dbc_printStrbuf },
    { "code", dbc_printCode },
    { "bytes", dbc_printBytes },
    { "float", dbc_printFloat },
    { "mat4", dbc_printMat4 },
    {"debug_pagechain", dbc_printPageChain },
    { "codeno", dbc_printInt32 },
    { "indent", dbc_printIndent },
    { "double", dbc_printDouble },

    #if DBC_64_BIT
    { "size_t", dbc_printUint64 },
    { "ssize_t", dbc_printInt64 },
    #else
    { "size_t", dbc_printUint32 },
    { "ssize_t", dbc_printInt32 },
    #endif
};


ErrorCode __dbc_constructor_print(void) {
    ErrorCode code = ERR_SUCCESS;

    for(size_t i = 0; i < sizeof(defaultPrinters) / sizeof(defaultPrinters[0]); i++) {
        if ((code = dbc_formatTagRegister(defaultPrinters[i].tag, defaultPrinters[i].printer)) != ERR_SUCCESS) {
            return code;
        }
    }

    return code;
}


ErrorCode __dbc_destructor_print(void) {
    return ERR_SUCCESS;
}


ErrorCode dbc_formatTagRegister(const char* tag, DBCPrettyPrinter printer) {
    if (!tag || tag[0] == '\0' || !printer) { return ERR_ILLEGAL_PARAMS; }

    size_t len = dbc_strlenC(tag);

    if (len > DBC_MAX_TAG_LENGTH) {
        return ERR_ILLEGAL_PARAMS;
    }

    for(size_t i = 0; i < len; i++) {
        if (tag[i] == ':') {
            return ERR_ILLEGAL_PARAMS;
        }
    }

    size_t index = fnv64(tag, len) % DBC_MAX_PRINT_TYPES;

    size_t stopIndex = index == 0 ? DBC_MAX_PRINT_TYPES : index - 1;

    while(true) {
        if (!tagnodes[index].printer) {
            memset(tagnodes[index].tag, 0, sizeof(tagnodes[index].tag));
            strncpy(tagnodes[index].tag, tag, DBC_MAX_TAG_LENGTH);
            tagnodes[index].printer = printer;
            return ERR_SUCCESS;
        }
        else if (dbc_strequalCToC(tag, tagnodes[index].tag)) {
            tagnodes[index].printer = printer;
            return ERR_SUCCESS;
        }
        else if (index == stopIndex) {
            return ERR_INSUFFICIENT_SPACE;
        }

        index = (index + 1) % DBC_MAX_PRINT_TYPES;
    }
}

#define DBC_PRINT_FLAG_NONEWLINE 0x01

static DBCTagNode* __dbc_printerFindByTag(const char* tag) {
    size_t hashindex = fnv64Str(tag) % DBC_MAX_PRINT_TYPES;

    while(tagnodes[hashindex].printer && !dbc_strequalCToC(tagnodes[hashindex].tag, tag)) {
        hashindex = (hashindex + 1) % DBC_MAX_PRINT_TYPES;
    }

    if (tagnodes[hashindex].printer) {
        return &tagnodes[hashindex];
    }

    return NULL;
}

uint32_t dbc_printimpl(DBCPrintBuffer* buffer, const char* fmt, va_list* args) {
    char tagbuf[DBC_MAX_TAG_LENGTH + 1];
    char modbuf[DBC_MAX_MODIFIER_LEN + 1];

    uint32_t flags = 0;
    const char* start = fmt;

    while(*fmt) {
        bool escaped = false;

        if (fmt[0] == '\\' && fmt[1] == '{') {
            fmt++; // skip the escape char
            escaped = true;
        }

        // We hit a tag
        if (
            fmt[0] == '{' &&
            ((fmt - start > 0 && fmt[-1] != '\\') || fmt - start == 0) &&
            !escaped
        ) {
            bool isMod = false;
            size_t tindex = 0;
            size_t mindex = 0;

            fmt++;

            // Extract the tag, and its modifier
            while(*fmt && fmt[0] != '}') {
                if (fmt[0] == ':') {
                    isMod = true;
                    fmt++;
                    continue;
                }

                if (isMod) {
                    if (mindex == DBC_MAX_MODIFIER_LEN) { break; }

                    modbuf[mindex] = fmt[0];
                    mindex++;
                }
                else {
                    if (tindex == DBC_MAX_TAG_LENGTH) { break; }

                    tagbuf[tindex] = fmt[0];
                    tindex++;
                }

                fmt++;
            }

            // Ensure we're actually at the end of the tag, in case we ran out of space
            while(*fmt && fmt[0] != '}') { fmt++; }


            if (tindex == 0) { // Hey, we didn't get a tag
                buffer->pushCstr(buffer, "/!\\", 3);
            }
            else {
                // Null terminate the buffers
                modbuf[mindex] = '\0';
                tagbuf[tindex] = '\0';

                //Locate the printer for this tag, then dispatch it, or write an error if not found
                DBCTagNode* tagnode = __dbc_printerFindByTag(tagbuf);

                if (tagnode) {
                    tagnode->printer(buffer, args, modbuf);
                }
                else {
                    buffer->pushCstr(buffer, "/?\\", 3);
                }
            }

        }
        else if (fmt[0] == '!') {
            if (fmt[1] == '\\' && fmt[2] == 'n') {
                flags |= DBC_PRINT_FLAG_NONEWLINE;
                fmt += 2;
            }
            else {
                buffer->pushChar(buffer, *fmt);
            }
        }
        else {
            buffer->pushChar(buffer, *fmt);
        }

        fmt++;
    }

    return flags;
}


size_t dbc_vformat(char* buf, size_t maxWrite, const char* fmt, va_list* args) {
    DBCStringPrintBuffer buffer = dbc_bufferUser(buf, maxWrite);
    dbc_printimpl((DBCPrintBuffer*)&buffer, fmt, args);
    return buffer.index;
}

size_t dbc_format(char* buf, size_t maxWrite, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);

    size_t res = dbc_vformat(buf, maxWrite, fmt, &args);

    va_end(args);
    return res;
}

void dbc_print(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);

    dbc_vprint(fmt, &args);

    va_end(args);
}

void dbc_vprint(const char* fmt, va_list* args) {
    DBCStdoutPrintBuffer buffer = dbc_bufferStdout();

    uint32_t flags = dbc_printimpl((DBCPrintBuffer*)&buffer, fmt, args);

    if (!(flags & DBC_PRINT_FLAG_NONEWLINE)) {
        buffer.pushChar((DBCPrintBuffer*)&buffer, '\n');
    }

    buffer.flush((DBCPrintBuffer*)&buffer);
}

void dbc_printVCompose(DBCPrintBuffer* buffer, const char* tag, va_list* arg) {
    DBCTagNode* tagnode = __dbc_printerFindByTag(tag);
    if (tagnode) {
        tagnode->printer(buffer, arg, "");
    }
    else {
        buffer->pushCstr(buffer, "/?\\", 3);
    }
}

void dbc_printCompose(DBCPrintBuffer* buffer, const char* tag, ...) {
    va_list arg;
    va_start(arg, tag);
    dbc_printVCompose(buffer, tag, &arg);
    va_end(arg);
}

void dbc_printVComposeMod(DBCPrintBuffer* buffer, const char* tag, const char* modifier, va_list* arg) {
    DBCTagNode* tagnode = __dbc_printerFindByTag(tag);

    if (tagnode) {
        tagnode->printer(buffer, arg, modifier);
    }
    else {
        buffer->pushCstr(buffer, "/?\\", 3);
    }
}


void dbc_printComposeMod(DBCPrintBuffer* buffer, const char* tag, const char* modifier, ...) {
    va_list arg;
    va_start(arg, modifier);
    dbc_printVComposeMod(buffer, tag, modifier, &arg);
    va_end(arg);
}


ErrorCode dbc_vstrbufFormat(strbuf* buf, const char* msg, va_list* args) {
    DBCStrbufPrintBuffer buffer = dbc_bufferStrbuf(buf);
    dbc_printimpl((DBCPrintBuffer*)&buffer, msg, args);
    return buffer.code;
}

ErrorCode strbufFormat(strbuf* buf, const char* msg, ...) {
    va_list args;
    va_start(args, msg);
    ErrorCode code = dbc_vstrbufFormat(buf, msg, &args);
    va_end(args);
    return code;
}

#define DBC_MAX_LOGS 256
#define DBC_MAX_LOG_NAME 32

typedef struct DBCLogInfo_t {
    char name[DBC_MAX_LOG_NAME];
    uint8_t level;
    DBCLogParamHook paramHook;
    DBCLogTextHook textHook;
    DBCOptFile file;
} DBCLogInfo;

static DBCLogInfo logs[DBC_MAX_LOGS];
static uint32_t nextLogID;

ErrorCode __dbc_constructor_log(void) {
    memset(logs, 0, sizeof(logs));
    nextLogID = 1;

    strncpy(logs[0].name, "DBC", DBC_MAX_LOG_NAME - 1);

    #if DBC_SUPPRESS_EARLY_OUTPUT
    logs[0].level = DBC_LOGLEVEL_FATAL;
    #else
    logs[0].level = DBC_CORE_LOG_LEVEL;
    #endif



    DBC_VERBOSE("Logging system initialized");

    return ERR_SUCCESS;
}

ErrorCode __dbc_destructor_log(void) {
    for(size_t i = 0; i < DBC_MAX_LOGS; i++) {
        dbc_fileClose(&logs[i].file);
    }

    return ERR_SUCCESS;
}


ErrorCode dbc_logCreate(const char* name, uint8_t logLevel, DBCLog* logOut) {
    if (!name || name[0] == '\0' || logLevel > DBC_LOGLEVEL_FATAL || !logOut) {
        return ERR_ILLEGAL_PARAMS;
    }

    if (nextLogID == DBC_MAX_LOGS) {
        *logOut = 0;
        return ERR_INSUFFICIENT_SPACE;
    }

    uint32_t id = nextLogID;
    nextLogID++;

    DBCLogInfo* info = &logs[id];

    strncpy(info->name, name, DBC_MAX_LOG_NAME - 1);
    info->level = logLevel;

    *logOut = id;

    return ERR_SUCCESS;
}

ErrorCode dbc_logDestroy(DBCLog log) {
     return ERR_NOT_IMPLEMENTED;
}

void dbc_logvWrite(DBCLog logid, uint8_t level, const char* msg, va_list* args) {
    uint8_t action = DBC_LOGACTION_FULLPRINT;
    char buf[4096];
    const char* leveltext;

    if (level < logs[logid].level) {
        return;
    }

    switch(level) {
        case 0: leveltext = "VERBOSE"; break;
        case 1: leveltext = "TRACE"; break;
        case 2: leveltext = "INFO"; break;
        case 3: leveltext = "WARN"; break;
        case 4: leveltext = "ERROR"; break;
        case 5: leveltext = "FATAL"; break;
        default: return;
    }


    if (logs[logid].paramHook) {
        va_list copy;
        va_copy(copy, *args);
        action = logs[logid].paramHook(logid, level, msg, &copy);
    }

    if (action == DBC_LOGACTION_CONSUME) { return; }

    memset(buf, 0, sizeof(buf));

    size_t offset = dbc_format(buf, sizeof(buf) - 1, "[{char*}][{char*}] ", logs[logid].name, leveltext);
    size_t msglen = dbc_vformat(buf + offset, sizeof(buf) - offset - 1, msg, args);

    size_t totalLen = offset + msglen;

    if (action & DBC_LOGACTION_ONLYSTDOUT) {
        dbc_print("{char*}", buf);
    }

    if (action & DBC_LOGACTION_ONLYFILE && logs[logid].file.valid) {
        dbc_fileWrite(&logs[logid].file, buf, totalLen);
        dbc_fileWrite(&logs[logid].file, "\n", 1);
    }

    if (logs[logid].textHook) {
        logs[logid].textHook(logid, level, buf);
    }
}

void dbc_logWrite(DBCLog logid, uint8_t level, const char* msg, ...) {
    va_list args;
    va_start(args, msg);
    dbc_logvWrite(logid, level, msg, &args);
    va_end(args);
}

ErrorCode dbc_logBindFile(DBCLog logid, strview path) {
    logs[logid].file = dbc_fileOpen(path, "wct", NULL);
    if (!logs[logid].file.valid) {
        return logs[logid].file.code;
    }

    return ERR_SUCCESS;
}

void dbc_logHookParams(DBCLog logid, DBCLogParamHook hook) {
    logs[logid].paramHook = hook;
}

void dbc_logHookText(DBCLog logid, DBCLogTextHook hook) {
    logs[logid].textHook = hook;
}

ErrorCode dbc_logSetLevel(DBCLog logid, uint8_t level) {
    if (logs[logid].name[0] == '\0') {
        return ERR_NO_MATCH;
    }

    if (level > DBC_LOGLEVEL_FATAL) {
        return ERR_ILLEGAL_PARAMS;
    }

    logs[logid].level = level;
    return ERR_SUCCESS;
}

uint8_t dbc_logGetLevel(DBCLog logid){
    if (logs[logid].name[0] == '\0') {
        return DBC_LOGLEVEL_VERBOSE;
    }
    else {
        return logs[logid].level;
    }
}

CPPEND