/*

#include "dbc/experimental/c.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"

#include "dbc/experimental/c/clanguage.h"

// ## GLOBAL VARIABLES
#pragma region Global




#pragma endregion



// ## C TOKEN ##
#pragma region CToken


#pragma endregion





#pragma endregion



// ## C TOKEN ARRAY ARRAY ##
#pragma region CTokenArrayArray
ErrorCode dbc_ctokArrArrAppend(DBCCTokenArrayArray* array, DBCCTokenArray* arrayToInsert) {
    if (array->count >= array->cap) {
        size_t tgt = array->count == 0 ? 1 : array->cap * 2;

        void* newm = dbc_allocOrResize(
            array->a,
            array->arrays,
            array->cap * sizeof(*array->arrays),
            tgt * sizeof(*array->arrays)
        );

        if (!newm) { return ERR_ALLOC_FAIL; }
        array->arrays = newm;
        array->cap = tgt;
    }

    memcpy(&array->arrays[array->count++], arrayToInsert, sizeof(*arrayToInsert));
    return ERR_SUCCESS;
}

DBCCTokenArray* dbc_ctokArrArrAt(DBCCTokenArrayArray* array, size_t index) {
    static DBCCTokenArray defaultArr = {0};
    return index < array->count ? &array->arrays[index] : &defaultArr;
}

void dbc_ctokArrArrClear(DBCCTokenArrayArray* array) {
    if (!array) { return; }

    for(size_t i = 0; i < array->count; i++) {
        dbc_ctokArrDeinit(&array->arrays[i]);
    }

    array->count = 0;
}

void dbc_ctokArrArrDeinit(DBCCTokenArrayArray* array) {
    if (!array) { return; }
    dbc_ctokArrArrClear(array);
    memset(array, 0, sizeof(*array));
}
#pragma endregion



// ## C SOURCE STREAM ##
#pragma region CSrcStream

#pragma endregion


// ## C TOKEN STREAM
#pragma region CTokStream

void dbc_ctokStreamDeinit(DBCCTokenStream* stream) {
    dbc_ctokStreamClear(stream);
    dbc_free(stream->a, stream->arrays);
    dbc_free(stream->a, stream->positions);
    memset(stream, 0, sizeof(*stream));
}

void dbc_ctokStreamClear(DBCCTokenStream* stream) {
    for(size_t i = 0; i < stream->count; i++) {
        dbc_ctokArrDeinit(&stream->arrays[i]);
    }

    stream->count = 0;
}

ErrorCode dbc_ctokStreamPushArray(DBCCTokenStream* stream, DBCCTokenArray* array) {
    if (array->count >= array->cap) {
        size_t tgt = stream->cap == 0 ? 10 : stream->cap * 2;

        void* newStr = dbc_allocOrResize(
            stream->a,
            stream->arrays,
            stream->cap * sizeof(*stream->arrays),
            tgt * sizeof(*stream->arrays)
        );

        if (!newStr) { return ERR_ALLOC_FAIL; }

        stream->arrays = newStr;

        void* newPos = dbc_allocOrResize(
            stream->a,
            stream->arrays,
            stream->cap * sizeof(*stream->positions),
            tgt * sizeof(*stream->positions)
        );

        if (!newPos) { return ERR_ALLOC_FAIL; }

        stream->positions = newPos;

        stream->cap = tgt;
    }

    memcpy(&stream->arrays[stream->count], array, sizeof(*array));
    stream->positions[stream->count++] = 0;

    return ERR_SUCCESS;
}

ErrorCode dbc_ctokStreamPushToken(DBCCTokenStream* stream, DBCCToken* token) {
    ErrorCode code;

    DBCCTokenArray arr = dbc_ctokArrInit(stream->a);
    if ((code = dbc_ctokArrAppend(&arr, token))) {
        return code;
    }

    if ((code = dbc_ctokStreamPushArray(stream, &arr))) {
        dbc_ctokArrDeinit(&arr);
        return code;
    }

    return ERR_SUCCESS;
}

DBCCToken* dbc_ctokStreamPeek(DBCCTokenStream* stream, ssize_t index) {
    static DBCCToken defaultToken = {
        .type = DBC_CTOK_INVALID
    };

    if (stream->count == 0) {
        return &defaultToken;
    }

    // Careful note! The top branch is valid at 0 because (count - pos) == 0, which is explicitly checked
    // But the bottom branch would give (pos - 0) == count, out of range!
    if (index >= 0) {
        ssize_t idx = (ssize_t)stream->count - 1;                       // Internal index of the top stream
        DBCCTokenArray* arr = &stream->arrays[idx];                     // top stream
        ssize_t remain = (ssize_t)arr->count - stream->positions[idx];  // How many tokens are left

        while(idx >= 0 && index > 0) {                                  // While we need to peek further, and have streams to peek
            if (remain > 0 && remain >= index) {                        // If this stream meets our needs, return a peek into it
                return &arr->tokens[stream->positions[idx] + index];
            }
            else {                                                      // Else, advance to next stream, considering partial fulfilling
                index -= remain;
                idx--;
                arr = &stream->arrays[idx];
                remain = (ssize_t)arr->count - stream->positions[idx];
            }
        }
    }
    else {
        ssize_t idx = (ssize_t)stream->count - 1;                       // Internal index of the top stream
        DBCCTokenArray* arr = &stream->arrays[idx];                     // top stream
        ssize_t used = (ssize_t)stream->positions[idx];                 // How many tokens we've already used

        while(idx >= 0 && index < 0) {                                  // While we need to peek further, and have streams to peek
            if (used > 0 && used >= -index) {                            // If this stream meets our needs, return a peek into it
                return &arr->tokens[stream->positions[idx] + index];
            }
            else {                                                      // Else, backtrack to prev stream, considering partial fulfilling
                index += used;
                idx--;
                arr = &stream->arrays[idx];
                used = (ssize_t)stream->positions[idx];
            }
        }
    }

    return &defaultToken;
}

ErrorCode dbc_ctokStreamAdvance(DBCCTokenStream* stream, size_t amt, DBCCTokenArray* output) {
    ErrorCode code;

    if (stream->count == 0) {
        return ERR_NO_DATA;
    }

    DBCCToken* tok = dbc_ctokStreamPeek(stream, 0);
    while(amt > 0 && tok->type != DBC_CTOK_INVALID) {
        if ((code = dbc_ctokArrAppend(output, tok))) { return code; }
        amt--;

        size_t idx = stream->count - 1;
        size_t* pos = &stream->positions[idx];
        DBCCTokenArray* arr = &stream->arrays[idx];

        if (++*pos == arr->count) {
            dbc_ctokArrDeinit(arr);
            *pos = 0;
            stream->count--;
        }

        tok = dbc_ctokStreamPeek(stream, 0);
    }

    return ERR_SUCCESS;
}

void dbc_ctokStreamDiscard(DBCCTokenStream* stream, size_t amt) {
    while(amt > 0 && stream->count > 0) {
        amt--;

        size_t idx = stream->count - 1;
        size_t* pos = &stream->positions[idx];
        DBCCTokenArray* arr = &stream->arrays[idx];

        if (++*pos == arr->count) {
            dbc_ctokArrDeinit(arr);
            *pos = 0;
            stream->count--;
        }
    }
}

ErrorCode dbc_ctokStreamExtendArray(DBCCTokenStream* stream, DBCCTokenArray* array) {
    if (stream->count == 0) { return ERR_INVALID_STATE; }

    DBCCTokenArray* top = &stream->arrays[stream->count - 1];

    ErrorCode code;
    for(size_t i = 0; i < array->count; i++) {
        if ((code = dbc_ctokArrAppend(top, &array->tokens[i]))) { return code; }
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_ctokStreamExtendToken(DBCCTokenStream* stream, DBCCToken* token) {
    if (stream->count == 0) { return ERR_INVALID_STATE; }
    return dbc_ctokArrAppend(&stream->arrays[stream->count - 1], token);
}


#pragma endregion


// ## C LEXER ##
#pragma region CLexer


#pragma endregion





DBCOptCASTNode dbc_cParseTokens(DBCCParser* parser, const DBCCTokenArray* tokens) {

}

DBCOptCASTNode dbc_cParseSource(DBCCParser* parser, strview source) {
    DBCOptCPreproResult preproResult = dbc_cpreproSource(parser->pre, source);
    if (!preproResult.valid) {
        return (DBCOptCASTNode){
            .code = preproResult.code,
            .error = preproResult.error
        };
    }

    DBCCTokenArray tokens = preproResult.value;
    DBCOptCASTNode result = dbc_cParseTokens(parser, &tokens);
    dbc_ctokArrDeinit(&tokens);
    return result;
}

DBCOptCASTNode dbc_cParseFile(DBCCParser* parser, strview path) {
    DBCOptCPreproResult preproResult = dbc_cpreproFile(parser->pre, path);
    if (!preproResult.valid) {
        return (DBCOptCASTNode){
            .code = preproResult.code,
            .error = preproResult.error
        };
    }

    DBCCTokenArray tokens = preproResult.value;
    DBCOptCASTNode result = dbc_cParseTokens(parser, &tokens);
    dbc_ctokArrDeinit(&tokens);
    return result;
}
*/
