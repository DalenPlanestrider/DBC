#include "dbc/format/json.h"
#include "dbc/core/string.h"
#include "dbc/math/hash.h"
#include "dbc/math/math.h"

CPPGUARD

static void dbc_jvalueDeinit(DBCJsonValue* value) {
    if (!value || !value->allocator) { return; }

    DBCAllocator* a = value->allocator;

    switch(value->type) {
        case DBC_JSON_NONE:
        case DBC_JSON_NULL:
        case DBC_JSON_BOOL:
        case DBC_JSON_INTEGER:
        case DBC_JSON_FLOATING:
            memset(value, 0, sizeof(*value));
            dbc_free(a, value);
            return;
        case DBC_JSON_STRING:
            dbc_free(a, value->value.string);
            memset(value, 0, sizeof(*value));
            dbc_free(a, value);
            return;
        case DBC_JSON_ARRAY:
            for(size_t i = 0; i < value->value.array.count; i++) {
                dbc_jvalueDeinit(value->value.array.array[i]);
            }
            dbc_free(a, value->value.array.array);
            memset(value, 0, sizeof(*value));
            dbc_free(a, value);
            return;
        case DBC_JSON_OBJECT:
            for(size_t i = 0; i < value->value.object.cap; i++) {
                if (value->value.object.keys[i]) {
                    dbc_jvalueDeinit(value->value.object.values[i]);
                    dbc_free(a, value->value.object.keys[i]);
                }
            }
            memset(value, 0, sizeof(*value));
            dbc_free(a, value);
            return;
    }

}


ErrorCode dbc_jarrayAppend(DBCJsonValue* json, DBCJsonValue* value) {
    PARAM_CHECK(json && value && json->type == DBC_JSON_ARRAY, return ERR_ILLEGAL_PARAMS; )
    if (!json->allocator) { return ERR_INVALID_STATE; }

    if (json->value.array.count >= json->value.array.cap) {
        size_t newSize = json->value.array.cap == 0 ? 10 : json->value.array.cap * 2;
        
        void* mem = dbc_allocOrResize(json->allocator,
            json->value.array.array,
            json->value.array.cap * sizeof(*json->value.array.array),
            newSize * sizeof(*json->value.array.array)
        );

        if (!mem) {
            return ERR_ALLOC_FAIL;
        }

        json->value.array.array = mem;
        json->value.array.cap = newSize;
    }


    json->value.array.array[json->value.array.count] = value;
    json->value.array.count++;
    return ERR_SUCCESS;
}

ErrorCode dbc_jarrayInsert(DBCJsonValue* json, size_t index, DBCJsonValue* value) {
    PARAM_CHECK(json && value && index <= json->value.array.count && json->type == DBC_JSON_ARRAY, return ERR_ILLEGAL_PARAMS; )
    if (!json->allocator) { return ERR_INVALID_STATE; }

    if (index == json->value.array.count) {
        return dbc_jarrayAppend(json, value);
    }

    if (json->value.array.count >= json->value.array.cap) {
        size_t newSize = json->value.array.cap == 0 ? 10 : json->value.array.cap * 2;
        
        void* mem = dbc_allocOrResize(json->allocator,
            json->value.array.array,
            json->value.array.cap * sizeof(*json->value.array.array),
            newSize * sizeof(*json->value.array.array)
        );

        if (!mem) {
            return ERR_ALLOC_FAIL;
        }

        json->value.array.array = mem;
        json->value.array.cap = newSize;
    }

    size_t amtToMove = json->value.array.count - index;
    memmove(json->value.array.array + index + 1, json->value.array.array + index, amtToMove * sizeof(DBCJsonValue*));
    json->value.array.array[index] = value;
    json->value.array.count++;

    return ERR_SUCCESS;
}

ErrorCode dbc_jarrayPop(DBCJsonValue* json) {
    PARAM_CHECK(json && json->type == DBC_JSON_ARRAY, return ERR_ILLEGAL_PARAMS; );
    if (!json->allocator) { return ERR_INVALID_STATE; }

    if (json->value.array.count == 0) { return ERR_SUCCESS; }

    dbc_jvalueDeinit(json->value.array.array[json->value.array.count - 1]);
    json->value.array.count--;

    return ERR_SUCCESS;
}

ErrorCode dbc_jarrayErase(DBCJsonValue* json, size_t index) {
    PARAM_CHECK(json && json->type == DBC_JSON_ARRAY && index <= json->value.array.count - 1, return ERR_ILLEGAL_PARAMS; );
    if (!json->allocator) { return ERR_INVALID_STATE; }

    if (index == json->value.array.count - 1) {
        return dbc_jarrayPop(json);
    }

    dbc_jvalueDeinit(json->value.array.array[index]);

    size_t amtToMove = json->value.array.count - index;
    memmove(json->value.array.array + index, json->value.array.array + index + 1, amtToMove * sizeof(DBCJsonValue*));
    json->value.array.count--;

    return ERR_NOT_IMPLEMENTED;
}

size_t dbc_jarraySize(DBCJsonValue* array) {
    return array->type == DBC_JSON_ARRAY ? array->value.array.count : 0;
}

DBCJsonValue* dbc_jarrayAt(DBCJsonValue* array, size_t index) {
    return array->type == DBC_JSON_ARRAY && index < array->value.array.count ?
        array->value.array.array[index] :
        NULL;
}

void dbc_jarrayClear(DBCJsonValue* json) {
    if (!json || json->type != DBC_JSON_ARRAY || json->value.array.count == 0) { return; }

    for(size_t i = 0; i < json->value.array.count; i++) {
        dbc_jvalueDeinit(json->value.array.array[i]);
    }

    json->value.array.count = 0;
}


bool dbc_jobjectContains(const DBCJsonValue* json, const char* key) {
    if (!json || !key || key[0] == '\0' || json->type != DBC_JSON_OBJECT) { return false; }

    uint64_t index = fnv64Str(key) % json->value.object.cap;

    while(json->value.object.keys[index]) {
        if (dbc_strequalCToC(key, json->value.object.keys[index])) {
            return true;
        }

        index = (index + 1) % json->value.object.cap;
    }

    return false;
}

DBCJsonValue* dbc_jobjectValue(const DBCJsonValue* json, const char* key) {
    if (!json || !key || key[0] == '\0' || json->type != DBC_JSON_OBJECT) { return NULL; }

    uint64_t index = fnv64Str(key) % json->value.object.cap;

    while(json->value.object.keys[index]) {
        if (dbc_strequalCToC(key, json->value.object.keys[index])) {
            return json->value.object.values[index];
        }

        index = (index + 1) % json->value.object.cap;
    }

    return NULL;
}

ErrorCode dbc_jobjectInsert(DBCJsonValue* json, const char* key, DBCJsonValue* value) {
    PARAM_CHECK(json && key && key[0] != '\0' && value && json->type == DBC_JSON_OBJECT, return ERR_ILLEGAL_PARAMS; );

    if (!json->value.object.keys) {
        json->value.object.keys = dbc_alloc(json->allocator, 10 * sizeof(char*));
        if (!json->value.object.keys) { return ERR_ALLOC_FAIL; }

        json->value.object.values = dbc_alloc(json->allocator, 10 * sizeof(DBCJsonValue*));
        if (!json->value.object.values) { return ERR_ALLOC_FAIL; }

        json->value.object.cap = 10;
        json->value.object.count = 0;

        memset(json->value.object.keys, 0, 10 * sizeof(char*));
    }

    uint64_t index = fnv64Str(key) % json->value.object.cap;

    while(json->value.object.keys[index]) {
        if (dbc_strequalCToC(key, json->value.object.keys[index])) {
            dbc_jvalueDeinit(json->value.object.values[index]);
            json->value.object.values[index] = value;
            return ERR_SUCCESS;
        }

        index = (index + 1) % json->value.object.cap;
    }

    size_t keyLen = dbc_strlenC(key);

    json->value.object.keys[index] = dbc_alloc(json->allocator, dbc_strlenC(key) + 1);
    if (!json->value.object.keys[index]) {
        return ERR_ALLOC_FAIL;
    }

    memset(json->value.object.keys[index], 0, keyLen + 1);
    memcpy(json->value.object.keys[index], key, keyLen);
    
    json->value.object.values[index] = value;
    json->value.object.count++;

    if ((double)json->value.object.count / (double)json->value.object.cap >= 0.75) {
        size_t newCap = json->value.object.cap * 2;
        char** newKeys = dbc_alloc(json->allocator, newCap * sizeof(char*));
        if (!newKeys) { return ERR_ALLOC_FAIL; }

        DBCJsonValue** newVals = dbc_alloc(json->allocator, newCap * sizeof(DBCJsonValue*));
        if (!newVals) { return ERR_ALLOC_FAIL; }

        memset(newKeys, 0, newCap * sizeof(char*));
        memset(newVals, 0, newCap * sizeof(DBCJsonValue*));

        for(size_t i = 0; i < json->value.object.cap; i++) {
            if (json->value.object.keys[i]) {
                uint64_t newIndex = fnv64Str(json->value.object.keys[i]) % newCap;

                while(newKeys[newIndex]) { newIndex = (newIndex + 1) % newCap; }

                newKeys[newIndex] = json->value.object.keys[i];
                newVals[newIndex] = json->value.object.values[i];
            }
        }

        dbc_free(json->allocator, json->value.object.keys);
        dbc_free(json->allocator, json->value.object.values);

        json->value.object.keys = newKeys;
        json->value.object.values = newVals;
        json->value.object.cap = newCap;
    }

    return ERR_SUCCESS;
}

size_t dbc_jobjectSize(const DBCJsonValue* json) {
    return (json && json->type == DBC_JSON_OBJECT) ? json->value.object.count : 0;
}

size_t dbc_jobjectKeys(const DBCJsonValue* json, const char** nullable keys) {
    if (!json || json->type != DBC_JSON_OBJECT) { return 0; }
    if (!keys) { return json->value.object.count; }

    size_t index = 0;
    for(size_t i = 0; i < json->value.object.cap; i++) {
        if (json->value.object.keys[i]) {
            keys[index] = json->value.object.keys[i];
            index++;
        }
    }

    return index;
}

typedef enum {
    DBC_JSTATE_START,
    DBC_JSTATE_OBJECT_OPEN,
    DBC_JSTATE_OBJECT_KEY,
    DBC_JSTATE_OBJECT_COLON,
    DBC_JSTATE_OBJECT_VAL_BEGIN,
    DBC_JSTATE_OBJECT_VAL,
    DBC_JSTATE_OBJECT_VAL_STR,
    DBC_JSTATE_OBJECT_COMMA_OR_CLOSE,
    DBC_JSTATE_ARRAY_OPEN,
    DBC_JSTATE_ARRAY_VAL,
    DBC_JSTATE_ARRAY_VAL_STR,
    DBC_JSTATE_ARRAY_COMMA_OR_CLOSE,
    DBC_JSTATE_HALT
} DBCJsonParseState;

typedef struct {
    DBCJsonValue* value;
    DBCJsonParseState state;
    str* childkey;
} DBCJsonNodeState;

typedef struct {
    DBCAllocator* tree;
    DBCAllocator* temp;

    strbuf keybuf;
    strbuf valbuf;

    DBCOptStream* stream;
    size_t loc;
    ErrorCode code;
    char chara;
    bool rewind;

    DBCJsonNodeState* stateStack;
    size_t stateStackSize;
    size_t stateStackCap;
} DBCJsonParseContext;



DBCOptJson dbc_jsonInit(DBCAllocator* nullable allocator) {
    DBCAllocator* a = allocator ? allocator : dbc_globalAllocator();

    DBCJsonValue* val = dbc_alloc(a, sizeof(DBCJsonValue));
    if (!val) { return (DBCOptJson){ .code = ERR_ALLOC_FAIL }; }

    memset(val, 0, sizeof(*val));

    val->allocator = a;
    val->type = DBC_JSON_OBJECT;

    return (DBCOptJson){
        .valid = true,
        .code = ERR_SUCCESS,
        .value = val
    };
}

void dbc_jsonDeinit(DBCJsonValue* value) {
    if (!value) { return; }
    dbc_jvalueDeinit(value);
}

DBCOptJson dbc_jsonParse(const char* string, DBCJsonContext* nullable context) {
    DBCOptSStream stream = dbc_sstreamFromCstr(string);
    if (!stream.base.valid) { return (DBCOptJson){ .code = stream.base.code }; }
    return dbc_jsonDeserialize((DBCOptStream*)&stream, context);
}






static ErrorCode __dbc_readJsonChar(DBCJsonParseContext* ctx) {
    if (!ctx->rewind) {
        DBCOptNumber osize = dbc_streamRead(ctx->stream, &ctx->chara, 1);
        if (osize.valid) { ctx->loc++; }
        return osize.code;
    }
    else {
        ctx->rewind = false;
        return ERR_SUCCESS;
    }
}

static void __dbc_jstateStart(DBCJsonParseContext* ctx) {
    if (!dbc_isWhitespace(ctx->chara)) {
        if (ctx->chara == '{') {
            DBCJsonValue* val = dbc_alloc(ctx->tree, sizeof(DBCJsonValue));
            if (!val) { ctx->code = ERR_ALLOC_FAIL; return; }

            memset(val, 0, sizeof(*val));

            val->type = DBC_JSON_OBJECT;
            val->allocator = ctx->tree;

            ctx->stateStack[0] = (DBCJsonNodeState){
                .state = DBC_JSTATE_OBJECT_OPEN,
                .value = val
            };

            ctx->stateStackSize++;
        }
        #if DBC_JSON_ALLOW_GLOBAL_ARRAY
        else if (ctx->chara == '[') {
            DBCJsonValue* val = dbc_alloc(ctx->tree, sizeof(DBCJsonValue));
            if (!val) { ctx->code = ERR_ALLOC_FAIL; return; }

            memset(val, 0, sizeof(*val));

            val->type = DBC_JSON_ARRAY;
            val->allocator = ctx->tree;            

            ctx->stateStack[0] = (DBCJsonNodeState){
                .state = DBC_JSTATE_ARRAY_OPEN,
                .value = val
            };

            ctx->stateStackSize++;
        }
        #endif
        else { ctx->code = ERR_PARSE_FAIL; }
    }
}

static void __dbc_jstateObjectOpen(DBCJsonParseContext* ctx) {
    if (!dbc_isWhitespace(ctx->chara)) {
        DBCJsonNodeState* top = &ctx->stateStack[ctx->stateStackSize - 1];

        if (ctx->chara == '"') { 
            top->state = DBC_JSTATE_OBJECT_KEY;
        }
        else if (ctx->chara == '}') { // Happens in case of empty object
            ctx->rewind = true;
            top->state = DBC_JSTATE_OBJECT_COMMA_OR_CLOSE;
        }
        else { ctx->code = ERR_PARSE_FAIL; }
    }
}

static void __dbc_jstateObjectKey(DBCJsonParseContext* ctx) {
    if (ctx->chara == '"' && !dbc_strbufEndsWithChar(&ctx->keybuf, '\\')) {
        DBCJsonNodeState* top = &ctx->stateStack[ctx->stateStackSize - 1];
        top->state = DBC_JSTATE_OBJECT_COLON;
    }
    else {
        ctx->code = dbc_strbufAppendChar(&ctx->keybuf, ctx->chara);
    }
}

static void __dbc_jstateObjectColon(DBCJsonParseContext* ctx) {
    if (!dbc_isWhitespace(ctx->chara)) {
        if (ctx->chara == ':') {
            DBCJsonNodeState* top = &ctx->stateStack[ctx->stateStackSize - 1];
            top->state = DBC_JSTATE_OBJECT_VAL_BEGIN;
        }
        else { ctx->code = ERR_PARSE_FAIL; }
    }
}

static void __dbc_jstateObjectValBegin(DBCJsonParseContext* ctx) {
    if (!dbc_isWhitespace(ctx->chara)) {
        DBCJsonNodeState* top = &ctx->stateStack[ctx->stateStackSize - 1];

        if (ctx->chara == '"') {
            top->state = DBC_JSTATE_OBJECT_VAL_STR;
        }
        else if (ctx->chara == '{') {
            top->childkey = dbc_strdupStrbuf(ctx->temp, &ctx->keybuf);

            if (ctx->stateStackSize >= ctx->stateStackCap - 1) {
                size_t newCap = ctx->stateStackCap * 2;
                void* mem = dbc_realloc(ctx->temp, ctx->stateStack, newCap * sizeof(*ctx->stateStack));
                if (!mem) { ctx->code = ERR_ALLOC_FAIL; return; }

                ctx->stateStackCap = newCap;
            }

            DBCJsonNodeState* newState = &ctx->stateStack[ctx->stateStackSize];
            newState->state = DBC_JSTATE_OBJECT_OPEN;
            newState->value = dbc_alloc(ctx->tree, sizeof(DBCJsonValue));

            if (!newState->value) { ctx->code = ERR_ALLOC_FAIL; return; }

            memset(newState->value, 0, sizeof(*newState->value));

            newState->value->allocator = ctx->tree;
            newState->value->type = DBC_JSON_OBJECT;

            ctx->stateStackSize++;

            // We have to transition the state now, cause when we return from the child
            // object, we'll be in this state. If we left it as OBJECT_VAL_BEGIN, it will
            // be in an inconsistent state, expecting a naked value in an object
            top->state = DBC_JSTATE_OBJECT_COMMA_OR_CLOSE;

            dbc_strbufClear(&ctx->keybuf);
            dbc_strbufClear(&ctx->valbuf);
        }
        else if (ctx->chara == '[') {
            top->childkey = dbc_strdupStrbuf(ctx->temp, &ctx->keybuf);

            if (ctx->stateStackSize >= ctx->stateStackCap - 1) {
                size_t newCap = ctx->stateStackCap * 2;
                void* mem = dbc_realloc(ctx->temp, ctx->stateStack, newCap * sizeof(*ctx->stateStack));
                if (!mem) { ctx->code = ERR_ALLOC_FAIL; return; }

                ctx->stateStackCap = newCap;
            }

            DBCJsonNodeState* newState = &ctx->stateStack[ctx->stateStackSize];
            newState->state = DBC_JSTATE_ARRAY_OPEN;
            newState->value = dbc_alloc(ctx->tree, sizeof(DBCJsonValue));

            if (!newState->value) { ctx->code = ERR_ALLOC_FAIL; return; }

            memset(newState->value, 0, sizeof(*newState->value));

            newState->value->allocator = ctx->tree;
            newState->value->type = DBC_JSON_ARRAY;

            ctx->stateStackSize++;

            top->state = DBC_JSTATE_OBJECT_COMMA_OR_CLOSE;

            dbc_strbufClear(&ctx->keybuf);
            dbc_strbufClear(&ctx->valbuf);
        }
        else {
            top->state = DBC_JSTATE_OBJECT_VAL;
            ctx->rewind = true;
        }

    }
}

static void __dbc_jstateObjectValStr(DBCJsonParseContext* ctx) {
    if (ctx->chara == '"' && !dbc_strbufEndsWithChar(&ctx->valbuf, '\\')) {
        DBCJsonNodeState* top = &ctx->stateStack[ctx->stateStackSize - 1];

        DBCJsonValue* newVal = dbc_alloc(ctx->tree, sizeof(DBCJsonValue));
        if (!newVal) { ctx->code = ERR_ALLOC_FAIL; return; }

        memset(newVal, 0, sizeof(*newVal));

        newVal->allocator = ctx->tree;
        newVal->type = DBC_JSON_STRING;
        newVal->value.string = dbc_strdupStrbuf(ctx->tree, &ctx->valbuf);

        if (top->value->type == DBC_JSON_OBJECT) {
            ctx->code = dbc_jobjectInsert(top->value, ctx->keybuf.data, newVal);
        }
        else if (top->value->type == DBC_JSON_ARRAY) {
            ctx->code = dbc_jarrayAppend(top->value, newVal);
        }

        dbc_strbufClear(&ctx->valbuf);
        dbc_strbufClear(&ctx->keybuf);

        top->state = DBC_JSTATE_OBJECT_COMMA_OR_CLOSE;
    }
    else {
        ctx->code = dbc_strbufAppendChar(&ctx->valbuf, ctx->chara);
    }
}

static void __dbc_jstateObjectVal(DBCJsonParseContext* ctx) {
    if (ctx->chara == ',' || ctx->chara == '}') {
        ctx->rewind = true;
        dbc_strbufTrimEnd(&ctx->valbuf);

        DBCJsonNodeState* top = &ctx->stateStack[ctx->stateStackSize - 1];

        DBCJsonValue* val = dbc_alloc(ctx->tree, sizeof(DBCJsonValue));
        if (!val) { ctx->code = ERR_ALLOC_FAIL; return; }

        memset(val, 0, sizeof(*val));

        val->allocator = ctx->tree;

        if (dbc_strequalCToStrbuf("true", &ctx->valbuf)) {
            val->type = DBC_JSON_BOOL;
            val->value.boolean = true;
        }
        else if (dbc_strequalCToStrbuf("false", &ctx->valbuf)) {
            val->type = DBC_JSON_BOOL;
            val->value.boolean = false;
        }
        else if (dbc_strequalCToStrbuf("NaN", &ctx->valbuf)) {
            val->type = DBC_JSON_FLOATING;
            val->value.floating = DBC_NAN;
        }
        else if (dbc_strequalCToStrbuf("Infinity", &ctx->valbuf)) {
            val->type = DBC_JSON_FLOATING;
            val->value.floating = DBC_INFINITY;
        }
        else if (dbc_strequalCToStrbuf("null", &ctx->valbuf)) {
            val->type = DBC_JSON_NULL;
        }
        else if (dbc_strbufContainsChar(&ctx->valbuf, '.')) {
            DBCOptNumberParse oparse = dbc_strToDouble(dbc_strviewFromStrbuf(&ctx->valbuf));

            if (!oparse.valid) {
                ctx->code = oparse.code;
                dbc_free(ctx->tree, val);
                return;
            }

            val->type = DBC_JSON_FLOATING;
            val->value.floating = oparse.value.f64;
        }
        else {
            DBCOptNumberParse oparse = dbc_strToI64(dbc_strviewFromStrbuf(&ctx->valbuf));

            if (!oparse.valid) {
                ctx->code = oparse.code;
                dbc_free(ctx->tree, val);
                return;
            }

            val->type = DBC_JSON_INTEGER;
            val->value.integer = oparse.value.i64;
        }

        if (top->value->type == DBC_JSON_OBJECT) {
            ctx->code = dbc_jobjectInsert(top->value, ctx->keybuf.data, val);
        }
        else if (top->value->type == DBC_JSON_ARRAY) {
            ctx->code = dbc_jarrayAppend(top->value, val);
        }
        else {
            ctx->code = ERR_LOGIC_TRAP;
        }

        dbc_strbufClear(&ctx->valbuf);
        dbc_strbufClear(&ctx->keybuf);

        top->state = DBC_JSTATE_OBJECT_COMMA_OR_CLOSE;
    }
    else {
        ctx->code = dbc_strbufAppendChar(&ctx->valbuf, ctx->chara);
    }
}

static void __dbc_jstateObjectCommaClose(DBCJsonParseContext* ctx) {
    if (!dbc_isWhitespace(ctx->chara)) {
        if (ctx->chara == ',') {
            DBCJsonNodeState* top = &ctx->stateStack[ctx->stateStackSize - 1];
            top->state = DBC_JSTATE_OBJECT_OPEN;
        }
        else if (ctx->chara == '}') {
            DBCJsonNodeState* top = &ctx->stateStack[ctx->stateStackSize - 1];

            if (ctx->stateStackSize == 1) {
                top->state = DBC_JSTATE_HALT;
            }
            else {
                DBCJsonNodeState* prev = &ctx->stateStack[ctx->stateStackSize - 2];

                if (prev->value->type == DBC_JSON_OBJECT) {
                    if (!prev->childkey) { top->state = ERR_LOGIC_TRAP; return; }

                    ctx->code = dbc_jobjectInsert(prev->value, prev->childkey->data, top->value);

                    dbc_free(ctx->temp, prev->childkey);
                    prev->childkey = NULL;

                    memset(top, 0, sizeof(*top));
                    ctx->stateStackSize--;
                }
                else if (prev->value->type == DBC_JSON_ARRAY) {
                    ctx->code = dbc_jarrayAppend(prev->value, top->value); 
                    memset(top, 0, sizeof(*top));
                    ctx->stateStackSize--;
                }
                else {
                    ctx->code = ERR_LOGIC_TRAP;
                }
            }
        }
        else {
            ctx->code = ERR_PARSE_FAIL;
        }
    }
}

static void __dbc_jstateArrayOpen(DBCJsonParseContext* ctx) {
    if (!dbc_isWhitespace(ctx->chara)) {
        DBCJsonNodeState* top = &ctx->stateStack[ctx->stateStackSize - 1];

        if (ctx->chara == '"') { 
            top->state = DBC_JSTATE_ARRAY_VAL_STR;
        }
        else if (ctx->chara == '[') {
            if (ctx->stateStackSize >= ctx->stateStackCap - 1) {
                size_t newCap = ctx->stateStackCap * 2;
                void* mem = dbc_realloc(ctx->temp, ctx->stateStack, newCap * sizeof(*ctx->stateStack));
                if (!mem) { ctx->code = ERR_ALLOC_FAIL; return; }

                ctx->stateStackCap = newCap;
            }

            DBCJsonNodeState* newState = &ctx->stateStack[ctx->stateStackSize];
            newState->state = DBC_JSTATE_ARRAY_OPEN;
            newState->value = dbc_alloc(ctx->tree, sizeof(DBCJsonValue));

            if (!newState->value) { ctx->code = ERR_ALLOC_FAIL; return; }

            newState->value->allocator = ctx->tree;
            newState->value->type = DBC_JSON_ARRAY;

            ctx->stateStackSize++;

            top->state = DBC_JSTATE_ARRAY_COMMA_OR_CLOSE;

            dbc_strbufClear(&ctx->keybuf);
            dbc_strbufClear(&ctx->valbuf);
        }
        else if (ctx->chara == '{') {
            if (ctx->stateStackSize >= ctx->stateStackCap - 1) {
                size_t newCap = ctx->stateStackCap * 2;
                void* mem = dbc_realloc(ctx->temp, ctx->stateStack, newCap * sizeof(*ctx->stateStack));
                if (!mem) { ctx->code = ERR_ALLOC_FAIL; return; }

                ctx->stateStackCap = newCap;
            }

            DBCJsonNodeState* newState = &ctx->stateStack[ctx->stateStackSize];
            newState->state = DBC_JSTATE_OBJECT_OPEN;
            newState->value = dbc_alloc(ctx->tree, sizeof(DBCJsonValue));

            if (!newState->value) { ctx->code = ERR_ALLOC_FAIL; return; }

            newState->value->allocator = ctx->tree;
            newState->value->type = DBC_JSON_OBJECT;

            ctx->stateStackSize++;

            top->state = DBC_JSTATE_ARRAY_COMMA_OR_CLOSE;

            dbc_strbufClear(&ctx->keybuf);
            dbc_strbufClear(&ctx->valbuf);
        }
        else if (ctx->chara == ']') { // Happens in case of empty array
            ctx->rewind = true;
            top->state = DBC_JSTATE_ARRAY_COMMA_OR_CLOSE;
        }
        else {
            ctx->rewind = true;
            top->state = DBC_JSTATE_ARRAY_VAL;
        }
    }
}

static void __dbc_jstateArrayValStr(DBCJsonParseContext* ctx) {
    if (ctx->chara == '"' && !dbc_strbufEndsWithChar(&ctx->valbuf, '\\')) {
        DBCJsonNodeState* top = &ctx->stateStack[ctx->stateStackSize - 1];

        DBCJsonValue* newVal = dbc_alloc(ctx->tree, sizeof(DBCJsonValue));
        if (!newVal) { ctx->code = ERR_ALLOC_FAIL; return; }

        newVal->allocator = ctx->tree;
        newVal->type = DBC_JSON_STRING;
        newVal->value.string = dbc_strdupStrbuf(ctx->tree, &ctx->valbuf);

        if (top->value->type == DBC_JSON_OBJECT) {
            ctx->code = dbc_jobjectInsert(top->value, ctx->keybuf.data, newVal);
        }
        else if (top->value->type == DBC_JSON_ARRAY) {
            ctx->code = dbc_jarrayAppend(top->value, newVal);
        }

        dbc_strbufClear(&ctx->valbuf);
        dbc_strbufClear(&ctx->keybuf);

        top->state = DBC_JSTATE_ARRAY_COMMA_OR_CLOSE;
    }
    else {
        ctx->code = dbc_strbufAppendChar(&ctx->valbuf, ctx->chara);
    }
}

static void __dbc_jstateArrayVal(DBCJsonParseContext* ctx) {
    if (ctx->chara == ',' || ctx->chara == ']') {
        ctx->rewind = true;
        dbc_strbufTrimEnd(&ctx->valbuf);

        DBCJsonNodeState* top = &ctx->stateStack[ctx->stateStackSize - 1];

        DBCJsonValue* val = dbc_alloc(ctx->tree, sizeof(DBCJsonValue));
        if (!val) { ctx->code = ERR_ALLOC_FAIL; return; }

        memset(val, 0, sizeof(*val));

        val->allocator = ctx->tree;

        if (dbc_strequalCToStrbuf("true", &ctx->valbuf)) {
            val->type = DBC_JSON_BOOL;
            val->value.boolean = true;
        }
        else if (dbc_strequalCToStrbuf("false", &ctx->valbuf)) {
            val->type = DBC_JSON_BOOL;
            val->value.boolean = false;
        }
        else if (dbc_strequalCToStrbuf("NaN", &ctx->valbuf)) {
            val->type = DBC_JSON_FLOATING;
            val->value.floating = DBC_NAN;
        }
        else if (dbc_strequalCToStrbuf("Infinity", &ctx->valbuf)) {
            val->type = DBC_JSON_FLOATING;
            val->value.floating = DBC_INFINITY;
        }
        else if (dbc_strequalCToStrbuf("null", &ctx->valbuf)) {
            val->type = DBC_JSON_NULL;
        }
        else if (dbc_strbufContainsChar(&ctx->valbuf, '.')) {
            DBCOptNumberParse oparse = dbc_strToDouble(dbc_strviewFromStrbuf(&ctx->valbuf));

            if (!oparse.valid) {
                ctx->code = oparse.code;
                dbc_free(ctx->tree, val);
                return;
            }

            val->type = DBC_JSON_FLOATING;
            val->value.floating = oparse.value.f64;
        }
        else {
            DBCOptNumberParse oparse = dbc_strToI64(dbc_strviewFromStrbuf(&ctx->valbuf));

            if (!oparse.valid) {
                ctx->code = oparse.code;
                dbc_free(ctx->tree, val);
                return;
            }

            val->type = DBC_JSON_INTEGER;
            val->value.integer = oparse.value.i64;
        }

        if (top->value->type == DBC_JSON_OBJECT) {
            ctx->code = dbc_jobjectInsert(top->value, ctx->keybuf.data, val);
        }
        else if (top->value->type == DBC_JSON_ARRAY) {
            ctx->code = dbc_jarrayAppend(top->value, val);
        }
        else {
            ctx->code = ERR_LOGIC_TRAP;
        }

        dbc_strbufClear(&ctx->valbuf);
        dbc_strbufClear(&ctx->keybuf);

        top->state = DBC_JSTATE_ARRAY_COMMA_OR_CLOSE;
    }
    else {
        ctx->code = dbc_strbufAppendChar(&ctx->valbuf, ctx->chara);
    } 
}

static void __dbc_jstateArrayCommaClose(DBCJsonParseContext* ctx) {
    if (!dbc_isWhitespace(ctx->chara)) {
        if (ctx->chara == ',') {
            DBCJsonNodeState* top = &ctx->stateStack[ctx->stateStackSize - 1];
            top->state = DBC_JSTATE_ARRAY_OPEN;
        }
        else if (ctx->chara == ']') {
            DBCJsonNodeState* top = &ctx->stateStack[ctx->stateStackSize - 1];

            if (ctx->stateStackSize == 1) {
                top->state = DBC_JSTATE_HALT;
            }
            else {
                DBCJsonNodeState* prev = &ctx->stateStack[ctx->stateStackSize - 2];

                if (prev->value->type == DBC_JSON_OBJECT) {
                    if (!prev->childkey) { top->state = ERR_LOGIC_TRAP; return; }

                    ctx->code = dbc_jobjectInsert(prev->value, prev->childkey->data, top->value);

                    dbc_free(ctx->temp, prev->childkey);
                    prev->childkey = NULL;

                    memset(top, 0, sizeof(*top));
                    ctx->stateStackSize--;
                }
                else if (prev->value->type == DBC_JSON_ARRAY) {
                    ctx->code = dbc_jarrayAppend(prev->value, top->value); 
                    memset(top, 0, sizeof(*top));
                    ctx->stateStackSize--;
                }
                else {
                    ctx->code = ERR_LOGIC_TRAP;
                }
            }
        }
        else {
            ctx->code = ERR_PARSE_FAIL;
        }
    }
}

DBCOptJson dbc_jsonDeserialize(DBCOptStream* stream, DBCJsonContext* nullable context) {
    PARAM_CHECK(stream, return (DBCOptJson){ .code = ERR_ILLEGAL_PARAMS }; );
    if (!stream->valid) { return (DBCOptJson){ .code = ERR_OPT_INVALID }; }

    DBCArena arena = {0};

    DBCAllocator* temp = context && context->tempAlloc ? context->tempAlloc : NULL;
    DBCAllocator* tree = context && context->treeAlloc ? context->treeAlloc : dbc_globalAllocator();

    if (!dbc_allocatorHasTrait(tree, DBC_ALLOCATOR_INDIVIDUAL_FREE)) {
        return (DBCOptJson){ .code = ERR_ALLOC_UNSUITABLE };
    }


    if (temp == NULL) {
        ErrorCode code;
        if ((code = dbc_arenaAllocatorInit(&arena))) {
            return (DBCOptJson){ .code = code };
        }

        temp = (DBCAllocator*)&arena;
    }
    
    DBCJsonParseContext ctx = {
        .stream = stream,
        .tree = tree,
        .temp = temp,
        .keybuf = dbc_strbufInit(temp),
        .valbuf = dbc_strbufInit(temp)
    };

    ctx.stateStackCap = 10;
    ctx.stateStack = dbc_alloc(temp, ctx.stateStackCap * sizeof(*ctx.stateStack));

    if (!ctx.stateStack) { return (DBCOptJson){ .code = ERR_ALLOC_FAIL }; }

    DBCJsonParseState state = DBC_JSTATE_START;

    do {
        if ((ctx.code = __dbc_readJsonChar(&ctx))) { break; }

        switch(state) {
            case DBC_JSTATE_START: __dbc_jstateStart(&ctx); break;
            case DBC_JSTATE_OBJECT_OPEN: __dbc_jstateObjectOpen(&ctx); break;
            case DBC_JSTATE_OBJECT_KEY: __dbc_jstateObjectKey(&ctx); break;
            case DBC_JSTATE_OBJECT_COLON: __dbc_jstateObjectColon(&ctx); break;
            case DBC_JSTATE_OBJECT_VAL_BEGIN: __dbc_jstateObjectValBegin(&ctx); break;
            case DBC_JSTATE_OBJECT_VAL_STR: __dbc_jstateObjectValStr(&ctx); break;
            case DBC_JSTATE_OBJECT_VAL: __dbc_jstateObjectVal(&ctx); break;
            case DBC_JSTATE_OBJECT_COMMA_OR_CLOSE: __dbc_jstateObjectCommaClose(&ctx); break;
            case DBC_JSTATE_ARRAY_OPEN: __dbc_jstateArrayOpen(&ctx); break;
            case DBC_JSTATE_ARRAY_VAL_STR: __dbc_jstateArrayValStr(&ctx); break;
            case DBC_JSTATE_ARRAY_VAL: __dbc_jstateArrayVal(&ctx); break;
            case DBC_JSTATE_ARRAY_COMMA_OR_CLOSE: __dbc_jstateArrayCommaClose(&ctx); break;
            default: ctx.code = ERR_LOGIC_TRAP; break;
        }

        state = ctx.stateStackSize > 0 ? ctx.stateStack[ctx.stateStackSize - 1].state : DBC_JSTATE_START;
        
    } while(ctx.code == ERR_SUCCESS && state != DBC_JSTATE_HALT);

    dbc_strbufDeinit(&ctx.keybuf);
    dbc_strbufDeinit(&ctx.valbuf);

    DBCOptJson returnval = {
        .valid = ctx.code == ERR_SUCCESS,
        .code = ctx.code,
        .errorLoc = ctx.code != ERR_SUCCESS ? ctx.loc : 0,
        .value = ctx.code == ERR_SUCCESS ? ctx.stateStack[0].value : NULL
    };

    if (ctx.code) {
        for(ssize_t i = ctx.stateStackSize - 1; i >= 0; i--) {
            dbc_jsonDeinit(ctx.stateStack[i].value);
        }
    }

    if (temp == (DBCAllocator*)&arena) { dbc_allocatorDeinit(temp); }
    else { dbc_allocatorReset(temp); }


    return returnval;
}

ErrorCode dbc_jsonSerialize(DBCOptStream* stream, const DBCJsonObject* object) {
    return ERR_NOT_IMPLEMENTED;
}

CPPEND