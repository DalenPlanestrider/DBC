#ifndef DBC_JSON_H
#define DBC_JSON_H

#include "dbc/core/allocator.h"
#include "dbc/core/stream.h"
#include "dbc/core/string.h"

CPPGUARD

typedef enum DBCJsonType_t {
    DBC_JSON_NONE,
    DBC_JSON_NULL,
    DBC_JSON_BOOL,
    DBC_JSON_INTEGER,
    DBC_JSON_FLOATING,
    DBC_JSON_STRING,
    DBC_JSON_ARRAY,
    DBC_JSON_OBJECT
} DBCJsonType;


struct DBCJsonArray_t;
struct DBCJsonObject_t;
struct DBCJsonValue_t;

struct DBCJsonArray_t {
    struct DBCJsonValue_t** array;
    size_t count;
    size_t cap;
};

struct DBCJsonObject_t {
    char** keys;
    struct DBCJsonValue_t** values;
    size_t count;
    size_t cap;
};

struct DBCJsonValue_t {
    DBCAllocator* allocator;
    DBCJsonType type;

    union {
        bool boolean;
        int64_t integer;
        double floating;
        str* string;
        struct DBCJsonArray_t array;
        struct DBCJsonObject_t object;
    } value;
};

typedef struct DBCJsonArray_t DBCJsonArray;
typedef struct DBCJsonObject_t DBCJsonObject;
typedef struct DBCJsonValue_t DBCJsonValue;



ErrorCode dbc_jarrayAppend(DBCJsonValue* array, DBCJsonValue* value);
ErrorCode dbc_jarrayInsert(DBCJsonValue* array, size_t index, DBCJsonValue* value);
ErrorCode dbc_jarrayPop(DBCJsonValue* array);
ErrorCode dbc_jarrayErase(DBCJsonValue* array, size_t index);
size_t dbc_jarraySize(DBCJsonValue* array);
DBCJsonValue* dbc_jarrayAt(DBCJsonValue* array, size_t index);
void dbc_jarrayClear(DBCJsonValue* array);



bool dbc_jobjectContains(const DBCJsonValue* object, const char* key);
DBCJsonValue* dbc_jobjectValue(const DBCJsonValue* object, const char* key);
ErrorCode dbc_jobjectInsert(DBCJsonValue* object, const char* key, DBCJsonValue* value);
size_t dbc_jobjectSize(const DBCJsonValue* object);
size_t dbc_jobjectKeys(const DBCJsonValue* object, const char** nullable keys);

typedef struct {
    bool valid;
    ErrorCode code;
    size_t errorLoc;
    DBCJsonValue* value;
} DBCOptJson;

typedef struct {
    DBCAllocator* treeAlloc;
    DBCAllocator* tempAlloc;
} DBCJsonContext;

DBCOptJson dbc_jsonInit(DBCAllocator* nullable allocator);
DBCOptJson dbc_jsonParse(const char* string, DBCJsonContext* nullable context);
DBCOptJson dbc_jsonDeserialize(DBCOptStream* stream, DBCJsonContext* nullable context);
ErrorCode dbc_jsonSerialize(DBCOptStream* stream, const DBCJsonObject* object);
void dbc_jsonDeinit(DBCJsonValue* json);

CPPEND
#endif //DBC_JSON_H
