#include "dbc/experimental/c/token.h"
#include "dbc/experimental/c/compiler.h"
#include "dbc/core/log.h"
#include "dbc/math/math.h"

const char* dbc_ctokenTypeName(DBCCTokenType type) {
    switch(type) {
        case DBC_CTOK_NONE: return "DBC_CTOK_NONE";
        case DBC_CTOK_SPACE: return "DBC_CTOK_SPACE";
        case DBC_CTOK_TAB: return "DBC_CTOK_TAB";
        case DBC_CTOK_NEWLINE: return "DBC_CTOK_NEWLINE";
        case DBC_CTOK_LINECOMMENT: return "DBC_CTOK_LINECOMMENT";
        case DBC_CTOK_BLOCKCOMMENT: return "DBC_CTOK_BLOCKCOMMENT";
        case DBC_CTOK_DOCCOMMENT: return "DBC_CTOK_DOCCOMMENT";
        case DBC_CTOK_IDENTIFIER: return "DBC_CTOK_IDENTIFIER";
        case DBC_CTOK_HASH: return "DBC_CTOK_HASH";
        case DBC_CTOK_INCLUDEPATH: return "DBC_CTOK_INCLUDEPATH";
        case DBC_CTOK_AMPERSAND: return "DBC_CTOK_AMPERSAND";
        case DBC_CTOK_ASTERISK: return "DBC_CTOK_ASTERISK";
        case DBC_CTOK_COLON: return "DBC_CTOK_COLON";
        case DBC_CTOK_COMMA: return "DBC_CTOK_COMMA";
        case DBC_CTOK_DOT: return "DBC_CTOK_DOT";
        case DBC_CTOK_SEMICOLON: return "DBC_CTOK_SEMICOLON";
        case DBC_CTOK_QUESTION: return "DBC_CTOK_QUESTION";
        case DBC_CTOK_ARROW: return "DBC_CTOK_ARROW";
        case DBC_CTOK_STRINGLIT: return "DBC_CTOK_STRINGLIT";
        case DBC_CTOK_CHARLIT: return "DBC_CTOK_CHARLIT";
        case DBC_CTOK_LPAREN: return "DBC_CTOK_LPAREN";
        case DBC_CTOK_RPAREN: return "DBC_CTOK_RPAREN";
        case DBC_CTOK_LCURLY: return "DBC_CTOK_LCURLY";
        case DBC_CTOK_RCURLY: return "DBC_CTOK_RCURLY";
        case DBC_CTOK_LSQUARE: return "DBC_CTOK_LSQUARE";
        case DBC_CTOK_RSQUARE: return "DBC_CTOK_RSQUARE";
        case DBC_CTOK_DECNUMBER: return "DBC_CTOK_DECNUMBER";
        case DBC_CTOK_PLUS: return "DBC_CTOK_PLUS";
        case DBC_CTOK_MINUS: return "DBC_CTOK_MINUS";
        case DBC_CTOK_DIV: return "DBC_CTOK_DIV";
        case DBC_CTOK_MOD: return "DBC_CTOK_MOD";
        case DBC_CTOK_PLUSASSIGN: return "DBC_CTOK_PLUSASSIGN";
        case DBC_CTOK_MINUSASSIGN: return "DBC_CTOK_MINUSASSIGN";
        case DBC_CTOK_MULASSIGN: return "DBC_CTOK_MULASSIGN";
        case DBC_CTOK_DIVASSIGN: return "DBC_CTOK_DIVASSIGN";
        case DBC_CTOK_MODASSIGN: return "DBC_CTOK_MODASSIGN";
        case DBC_CTOK_INCREMENT: return "DBC_CTOK_INCREMENT";
        case DBC_CTOK_DECREMENT: return "DBC_CTOK_DECREMENT";
        case DBC_CTOK_LSHIFT: return "DBC_CTOK_LSHIFT";
        case DBC_CTOK_RSHIFT: return "DBC_CTOK_RSHIFT";
        case DBC_CTOK_LSHIFTASSIGN: return "DBC_CTOK_LSHIFTASSIGN";
        case DBC_CTOK_RSHIFTASSIGN: return "DBC_CTOK_RSHIFTASSIGN";
        case DBC_CTOK_LNOT: return "DBC_CTOK_LNOT";
        case DBC_CTOK_LAND: return "DBC_CTOK_LAND";
        case DBC_CTOK_LOR: return "DBC_CTOK_LOR";
        case DBC_CTOK_BNOT: return "DBC_CTOK_BNOT";
        case DBC_CTOK_BOR: return "DBC_CTOK_BOR";
        case DBC_CTOK_BXOR: return "DBC_CTOK_BXOR";
        case DBC_CTOK_BANDASSIGN: return "DBC_CTOK_BANDASSIGN";
        case DBC_CTOK_BORASSIGN: return "DBC_CTOK_BORASSIGN";
        case DBC_CTOK_BXORASSIGN: return "DBC_CTOK_BXORASSIGN";
        case DBC_CTOK_BNOTASSIGN: return "DBC_CTOK_BNOTASSIGN";
        case DBC_CTOK_VARARG: return "DBC_CTOK_VARARG";
        case DBC_CTOK_LEQUAL: return "DBC_CTOK_LEQUAL";
        case DBC_CTOK_LESS: return "DBC_CTOK_LESS";
        case DBC_CTOK_GEQUAL: return "DBC_CTOK_GEQUAL";
        case DBC_CTOK_GREATER: return "DBC_CTOK_GREATER";
        case DBC_CTOK_NEQUAL: return "DBC_CTOK_NEQUAL";
        case DBC_CTOK_EQUAL: return "DBC_CTOK_EQUAL";
        case DBC_CTOK_ASSIGN: return "DBC_CTOK_ASSIGN";
        case DBC_CTOK_INVALID: return "DBC_CTOK_INVALID";
        default: return "Unknown";
    }
}


DBCCToken* dbc_ctokenCreate(DBCAllocator* allocator, const DBCCTokenInfo* tokenInfo) {
    DBC_ASSERT(allocator && tokenInfo, "Used invalid allocator/provided invalid token info");
    DBC_ASSERT(dbc_allocatorHasTrait(allocator, DBC_ALLOCATOR_ARENA_FREE), "Tried to allocate a token from a non-arena allocator");

    DBCCToken* token = dbc_alloc(allocator, sizeof(DBCCToken));
    if (!token) { return NULL; }

    memset(token, 0, sizeof(*token));

    if (!((token->content = dbc_strdupStrviewPtr(allocator, &tokenInfo->content)))) {
        return NULL;
    }

    token->a = allocator;
    token->col = tokenInfo->col;
    token->line = tokenInfo->line;
    token->type = tokenInfo->type;
    token->fileid = tokenInfo->fileid;
    token->flags = tokenInfo->flags;
    token->expandedFrom = tokenInfo->expandedFrom;

    return token;
}

DBCCToken* dbc_ctokenDup(DBCCToken* token) {
    DBCCToken* newToken = dbc_alloc(token->a, sizeof(DBCCToken));
    if (!newToken) { return NULL; }

    newToken->a = token->a;
    newToken->line = token->line;
    newToken->col = token->col;
    newToken->flags = token->flags;
    newToken->type = token->type;
    newToken->fileid = token->fileid;
    newToken->content = dbc_strdup(newToken->a, token->content);
    newToken->expandedFrom = token->expandedFrom;

    return newToken;
}

bool dbc_ctokenIsNLBWS(const DBCCToken* tok) {
    return tok->type == DBC_CTOK_SPACE || tok->type == DBC_CTOK_TAB || tok->type == DBC_CTOK_CONTINUEDLINE;
}

bool dbc_ctokenIsWhitespace(const DBCCToken* tok) {
    return
        tok->type == DBC_CTOK_SPACE ||
        tok->type == DBC_CTOK_TAB ||
        tok->type == DBC_CTOK_CONTINUEDLINE ||
        tok->type == DBC_CTOK_NEWLINE;
}

bool dbc_ctokenIsComment(const DBCCToken* tok) {
    return
        tok->type == DBC_CTOK_LINECOMMENT ||
        tok->type == DBC_CTOK_BLOCKCOMMENT ||
        tok->type == DBC_CTOK_DOCCOMMENT;
}

void dbc_ctokenDeinit(DBCCToken* token) {
    if (!token) { return; }

    if (token->content) {
        DBCAllocator* a = token->content->allocator;
        memset(token->content, 0, sizeof(*token->content));
        dbc_free(a, token->content);
    }


    memset(token, 0, sizeof(*token));
}

void dbc_ctokenPrint(const DBCCToken* tok) {
    if (!tok) {
        DBC_INFO("NULL TOKEN!! VERY BAD!!");
        return;
    }

    if (!tok->content) {
        DBC_INFO("{char*} NULL", dbc_ctokenTypeName(tok->type));
        return;
    }

    if (tok->content->len == 1) {
        if (tok->content->data[0] == ' ') {
            DBC_INFO("{char*} '{char}'", dbc_ctokenTypeName(tok->type), *tok->content->data);
        }
        else {
            DBC_INFO("{char*} {char}", dbc_ctokenTypeName(tok->type), *tok->content->data);
        }
    }
    else {
        DBC_INFO("{char*} {char*:esc}", dbc_ctokenTypeName(tok->type), tok->content->data);
    }
}

/*
ErrorCode dbc_ctokenClone(DBCCToken* output, const DBCCToken* tok) {
str* cont = dbc_strdupStr(tok->content->allocator, tok->content);
if (!cont) {
    return ERR_ALLOC_FAIL;
}

*output = *tok;
output->content = cont;
return ERR_SUCCESS;
}
*/

ErrorCode dbc_ctokensDuplicateArray(DBCArray* dest, const DBCArray* src) {
ErrorCode code = ERR_SUCCESS;

*dest = dbc_arrayInit(DBCCToken*, src->allocator);
if ((code = dbc_arrayReserve(dest, src->size))) { return code; }

foreach(DBCCToken**, tok, (DBCArray*)src) {
    DBCCToken* t = *tok;
    if ((code = dbc_arrayPush(dest, &t))) { return code; }
}

return code;
}

ErrorCode dbc_ctokensDuplicateToken(DBCArray* dest, DBCCToken* token) {
return dbc_arrayPush(dest, &token);
}


bool __dbc_ctokEq(DBCIter* a, DBCIter* b) {
return a->container == b->container && a->defaultData.index.value == b->defaultData.index.value;
}

ErrorCode __dbc_ctokNext(DBCIter* i) {
DBCCTokenArray* a = i->container;
if (i->defaultData.index.value < a->count) {
    i->defaultData.index.value++;
    return ERR_SUCCESS;
}

return ERR_INVALID_STATE;
}

void* __dbc_ctokDeref(DBCIter* i) {
DBCCTokenArray* a = i->container;
if (i->defaultData.index.value < a->count) {
    return a->tokens[i->defaultData.index.value];
}
else { return NULL; }
}

DBCIter __dbc_ctokBeg(void* arr) {
DBCCTokenArray* a = arr;

return (DBCIter){
    .container = a,
    .defaultData.index.value = 0,
    .equals = __dbc_ctokEq,
    .next = __dbc_ctokNext,
    .deref = __dbc_ctokDeref,
};
}

DBCIter __dbc_ctokEnd(void* arr) {
DBCCTokenArray* a = arr;

return (DBCIter){
    .container = a,
    .defaultData.index.value = a->count,
    .equals = __dbc_ctokEq,
    .next = __dbc_ctokNext,
    .deref = __dbc_ctokDeref,
};
}

ErrorCode dbc_ctokensReserve(DBCCTokenArray* array, size_t amt) {
PARAM_CHECK(array && amt, return ERR_ILLEGAL_PARAMS; )
if (!array->a) { return ERR_NO_ALLOCATOR; }

if (array->count >= amt) { return ERR_SUCCESS; }

void* newm = dbc_allocOrResize(
    array->a,
    array->tokens,
    array->cap * sizeof(*array->tokens),
        amt * sizeof(*array->tokens)
    );

    if (!newm) { return ERR_ALLOC_FAIL; }

    array->tokens = newm;
    array->cap = amt;

    return ERR_SUCCESS;
}

DBCCToken* dbc_ctokensAt(DBCCTokenArray* array, size_t index) {
    static DBCCToken defaultToken = {
        .type = DBC_CTOK_INVALID
    };

    return array && index < array->count ? array->tokens[index] : &defaultToken;
}

void dbc_ctokensDeinit(DBCCTokenArray* array) {
    if (!array || !array->a) { return; }

    dbc_ctokensClear(array);
    dbc_free(array->a, array->tokens);
    memset(array, 0, sizeof(*array->tokens));
}

void dbc_ctokensClear(DBCCTokenArray* array) {
    if (!array) { return; }
    array->count = 0;
}

ErrorCode dbc_ctokensCopy(DBCCTokenArray* dest, const DBCCTokenArray* src) {
    PARAM_CHECK(dest && src, return ERR_ILLEGAL_PARAMS; );

    ErrorCode code;

    *dest = dbc_ctokensInit(src->a);
    if ((code = dbc_ctokensReserve(dest, src->count))) { return code; }

    memcpy(dest->tokens, src->tokens, src->count * sizeof(*src->tokens));
    dest->count = src->count;

    return ERR_SUCCESS;
}

ErrorCode dbc_ctokensExtend(DBCCTokenArray* dest, const DBCCTokenArray* src) {
    PARAM_CHECK(dest && src, return ERR_ILLEGAL_PARAMS; );

    ErrorCode code = ERR_SUCCESS;
    for(size_t i = 0; i < src->count; i++) {
        if ((code = dbc_ctokensAppend(dest, src->tokens[i]))) {
            return code;
        }
    }

    return code;
}

ErrorCode dbc_ctokensAppend(DBCCTokenArray* dest, DBCCToken* src) {
    PARAM_CHECK(dest && src, return ERR_ILLEGAL_PARAMS; )

    if (dest->count >= dest->cap) {
        if (!dest->a) { return ERR_NO_ALLOCATOR; }

        dbc_vecExpand(dest->a, dest->tokens, dest->cap) else {
            return ERR_ALLOC_FAIL;
        }
    }

    dest->tokens[dest->count++] = src;

    return ERR_SUCCESS;
}

void dbc_ctokensPop(DBCCTokenArray* array) {
    if (!array || array->count == 0) { return; }
    array->count--;
}


void dbc_ctokensPrint(const DBCCTokenArray* array) {
    if (!array) { return; }

    for(size_t i = 0; i < array->count; i++) {
        dbc_ctokenPrint(array->tokens[i]);
    }
}

ErrorCode dbc_ctokensSerialize(const DBCCTokenArray* array, DBCOptStream* stream) {
    PARAM_CHECK(array && stream, return ERR_ILLEGAL_PARAMS; )
    if (!stream->valid) { return ERR_OPT_INVALID; }

    char escaped[8];
    size_t escct;

    for(size_t i = 0; i < array->count; i++) {
        const DBCCToken* tok = array->tokens[i];

        if (tok->type == DBC_CTOK_INVALID) {
            DBC_ERROR("Token stream contains an invalid token");
            return ERR_INVALID_STATE;
        }
        else if (tok->type == DBC_CTOK_CHARLIT) {
            char c = '\'';
            escct = dbc_escapeUnprintable(*tok->content->data, escaped);
            dbc_streamWrite(stream, &c, 1);
            dbc_streamWrite(stream, escaped, escct);
            dbc_streamWrite(stream, &c, 1);
        }
        else if (tok->type == DBC_CTOK_STRINGLIT) {
            char c = '"';
            dbc_streamWrite(stream, &c, 1);

            for(size_t j = 0; j < tok->content->len; j++) {
                escct = dbc_escapeUnprintable(tok->content->data[j], escaped);
                dbc_streamWrite(stream, escaped, escct);
            }

            dbc_streamWrite(stream, &c, 1);
        }
        else {
            size_t written = 0;
            DBCOptNumber optNumber;

            do {
                optNumber = dbc_streamWrite(stream, tok->content->data, tok->content->len);
                if (optNumber.valid) { written += optNumber.val.size; }
            } while(optNumber.valid && written < tok->content->len);

            if (!optNumber.valid) { return optNumber.code; }
        }
    }

    return ERR_SUCCESS;
}

void dbc_ctokensRemoveWhitespace(DBCCTokenArray* tokens) {
    size_t windex = 0;
    size_t removed = 0;
    for(size_t i = 0; i < tokens->count; i++) {
        tokens->tokens[windex] = tokens->tokens[i];
        if (!dbc_ctokenIsWhitespace(tokens->tokens[i])) { windex++; }
        else { removed++; }
    }

    tokens->count -= removed;
}






ErrorCode __dbc_ctoksrcZone(void* self, uint32_t range, DBCCTokenStream* output, ssize_t* centerOut) {
    ErrorCode code = ERR_SUCCESS;
    DBCCTokenSource* src = self;

    size_t nonWhiteTokens = 0;
    ssize_t start = 0;

    while(nonWhiteTokens < range && src->peek(src, start)->type != DBC_CTOK_INVALID) {
        start--;
        if (!dbc_ctokenIsWhitespace(src->peek(src, start))) { nonWhiteTokens++; }
    }

    if (src->peek(src, start)->type == DBC_CTOK_INVALID) { start++; }

    ssize_t end = 0;
    nonWhiteTokens = 0;

    while(nonWhiteTokens < range && src->peek(src, end)->type != DBC_CTOK_INVALID) {
        end++;
        if (!dbc_ctokenIsWhitespace(src->peek(src, end))) { nonWhiteTokens++; }
    }

    if (src->peek(src, end)->type == DBC_CTOK_INVALID) { end--; }

    ssize_t windex = 0;
    for(ssize_t i = start; i < end; i++) {
        DBCCToken* tok = src->peek(src, i);

        try(dbc_ctokensAppend(&output->tokens, tok)) { return code; }
        if (i == 0) { *centerOut = windex; }

        windex++;
    }

    return code;
}



ErrorCode __dbc_ctokStreamAdvance(void* stream, size_t amt, DBCCTokenArray* tokensOut) {
    DBC_ASSERT(stream && tokensOut, "Illegal params");

    DBCCTokenStream* s = stream;
    size_t remain = s->tokens.count - s->pos;

    ErrorCode code = ERR_SUCCESS;
    size_t bound = MIN(remain, amt);
    for(size_t i = 0; i < bound; i++) {
        try(dbc_ctokensAppend(tokensOut, s->tokens.tokens[s->pos++])) {
            return code;
        }
    }

    return code;
}

void __dbc_ctokStreamDiscard(void* stream, size_t amt) {
    DBC_ASSERT(stream, "Illegal params");

    DBCCTokenStream* s = stream;
    size_t remain = s->tokens.count - s->pos;
    s->pos += MIN(remain, amt);
}

DBCCToken* __dbc_ctokStreamPeek(void* stream, ssize_t dist) {
    DBC_ASSERT(stream, "Illegal params");

    DBCCTokenStream* s = stream;

    size_t remain = dbc_satSubus(s->tokens.count, s->pos);
    size_t before = s->pos;

    static DBCCToken defaultToken = {
        .type = DBC_CTOK_INVALID
    };

    if (dist > 0) {
        if (dist >= remain) {
            return &defaultToken;
        }
        else {
            return s->tokens.tokens[s->pos + dist];
        }
    }
    else if (dist < 0) {
        return -dist > before ? &defaultToken : s->tokens.tokens[s->pos + dist];
    }
    else {
        return s->pos >= s->tokens.count ? &defaultToken : s->tokens.tokens[s->pos];
    }
}

ErrorCode __dbc_ctokStreamAppend(void* stream, DBCCToken* token) {
    DBC_ASSERT(stream && token, "Illegal params");

    DBCCTokenStream* s = stream;
    return dbc_ctokensAppend(&s->tokens, token);
}

ErrorCode __dbc_ctokStreamExtend(void* stream, const DBCCTokenArray* tokens) {
    DBC_ASSERT(stream && tokens, "Illegal params");

    DBCCTokenStream* s = stream;
    return dbc_ctokensExtend(&s->tokens, tokens);
}
