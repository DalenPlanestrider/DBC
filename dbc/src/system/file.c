#include "dbc/system/file.h"
#include "dbc/core/allocator.h"
#include "dbc/core/core.h"
#include "dbc/core/stream.h"
#include "dbc/core/string.h"
#include "dbc/system/os.h"


DBCOptNumber dbc_fileReadIntoStrbuf(DBCOptFile* file, strbuf* buf) {
    char data[DBC_PAGESIZE + 1]; // Align to page boundary cause on linux, procfs cares about that
    DBCOptNumber read = {0};
    ErrorCode code = ERR_SUCCESS;

    size_t total = 0;

    do {
        read = dbc_fileRead(file, data, sizeof(data) - 1);
        if (read.valid) {
            data[read.val.size] = '\0';
            code = dbc_strbufAppendCstr(buf, data);
            total += read.val.size;
        }
        else {
            code = read.code;
        }
    } while(read.valid && read.val.size == sizeof(data) - 1 && code == ERR_SUCCESS);

    return (DBCOptNumber){
        .valid = code == ERR_SUCCESS,
        .code = code,
        .val.size = total
    };
}

str* dbc_fileReadAllAsText(strview path) {
    if (!dbc_fileExists(path)) { return NULL; }

    size_t fsize = dbc_fileSize(path);

    DBCAllocator* a = dbc_globalAllocator();
    str* string = dbc_alloc(a, sizeof(str) + fsize + 1);
    if (!string) { return NULL; }

    string->allocator = a;
    string->len = fsize;

    DBCOptFile f;
    defer(f = dbc_fileOpen(path, "r", NULL), dbc_fileClose(&f)) {
        if (!f.valid) {
            dbc_free(string->allocator, string);
            return NULL;
        }

        dbc_fileRead(&f, string->data, fsize);
        string->data[fsize] = '\0';
    }

    return string;
}

DBCOptNumber dbc_fileWriteExact(DBCOptFile* file, const void* buf, size_t bytes) {
    size_t amtWritten = 0;

    const uint8_t* b = buf;

    do {
        DBCOptNumber onum = dbc_fileWrite(file, b + amtWritten, bytes - amtWritten);
        if (!onum.valid) {
            return (DBCOptNumber){
                .type = DBC_NUMBER_SIZE,
                .code = onum.code,
                .val.size = amtWritten
            };
        }

        amtWritten += onum.val.size;
    } while(amtWritten < bytes);

    return (DBCOptNumber){
        .valid = true,
        .type = DBC_NUMBER_SIZE,
        .val.size = amtWritten
    };
}

