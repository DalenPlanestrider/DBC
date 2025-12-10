#define DBC_INTERNAL
#include "dbc/experimental/c/preprocessor.h"
#include "dbc/experimental/c/token.h"
#include "dbc/experimental/c/lexer.h"
#include "dbc/experimental/c/compiler.h"

#include "dbc/math/math.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"

const char* dbc_cpreStateName(DBCCPreproState state) {
    switch(state) {
        case DBC_CPRE_HALT: return "DBC_CPRE_HALT";
        case DBC_CPRE_BEGIN: return "DBC_CPRE_BEGIN";
        case DBC_CPRE_DIRECTIVE: return "DBC_CPRE_DIRECTIVE";
        case DBC_CPRE_MACRODEF_IDENTIFIER: return "DBC_CPRE_MACRODEF_IDENTIFIER";
        case DBC_CPRE_MACRODEF_ARGS: return "DBC_CPRE_MACRODEF_ARGS";
        case DBC_CPRE_UNDEF_IDENTIFIER: return "DBC_CPRE_UNDEF_IDENTIFIER";
        case DBC_CPRE_DEFBODY: return "DBC_CPRE_DEFBODY";
        case DBC_CPRE_IFEXPR: return "DBC_CPRE_IFEXPR";
        case DBC_CPRE_INCPATH: return "DBC_CPRE_INCPATH";
        case DBC_CPRE_SKIPWS: return "DBC_CPRE_SKIPWS";
        case DBC_CPRE_CONDITION: return "DBC_CPRE_CONDITION";
        case DBC_CPRE_ELIF_CONDITION: return "DBC_CPRE_ELIF_CONDITION";
        case DBC_CPRE_DEF_CONDITION: return "DBC_CPRE_DEF_CONDITION";
        case DBC_CPRE_NDEF_CONDITION: return "DBC_CPRE_NDEF_CONDITION";
        case DBC_CPRE_DEF_ELIF_CONDITION: return "DBC_CPRE_DEF_ELIF_CONDITION";
        case DBC_CPRE_NDEF_ELIF_CONDITION: return "DBC_CPRE_NDEF_ELIF_CONDITION";
        case DBC_CPRE_DROP: return "DBC_CPRE_DROP";
        case DBC_CPRE_EATLINE: return "DBC_CPRE_EATLINE";
        case DBC_CPRE_ERRMSG: return "DBC_CPRE_ERRMSG";
        case DBC_CPRE_WARNMSG: return "DBC_CPRE_WARNMSG";
        default: return "Unknown";
    }
}







ErrorCode __dbc_ctokWeftAdvance(void* w, size_t amt, DBCCTokenArray* nullable tokensOut) {
    DBC_ASSERT(w, "Illegal params");

    DBCCTokenWeft* weft = w;
    ErrorCode code;

    while(amt > 0) {
        if (weft->count == 0) { return ERR_SUCCESS; }

        DBCCTokenStream* stream =  &weft->streams[weft->count - 1];
        DBC_ASSERT(stream, "No stream to advance");

        DBCCToken* tok = dbc_ctokensAt(&stream->tokens, stream->pos++);
        DBC_ASSERT(tok, "Logic error, invalid position in stream");

        if (tokensOut) {
            if ((code = dbc_ctokensAppend(tokensOut, tok))) {
                return code;
            }
        }

        amt--;

        if (stream->pos == stream->tokens.count) {
            dbc_ctokensDeinit(&stream->tokens);
            weft->count--;
        }
    }

    return ERR_SUCCESS;
}

void __dbc_ctokWeftDiscard(void* weft, size_t amt) {
    DBC_ASSERT(weft, "Illegal params");

    for(size_t i = 0; i < amt; i++) {
        __dbc_ctokWeftAdvance(weft, amt, NULL);
    }
}

DBCCToken* __dbc_ctokWeftPeek(void* w, ssize_t dist) {
    DBC_ASSERT(w, "Illegal params");

    static DBCCToken defaultToken = {
        .type = DBC_CTOK_INVALID
    };

    DBCCTokenWeft* weft = w;

    if (weft->count == 0) { return &defaultToken; }

    ssize_t required = dist >= 0 ? dist : -dist;
    ssize_t idx;

    if (dbc_safeCastus(&idx, weft->count - 1)) { return &defaultToken; }

    while(required >= 0 && idx >= 0) {
        DBCCTokenStream* stream = &weft->streams[idx];
        DBC_ASSERT(stream, "Logic error, stream list has invalid entry");

        ssize_t tokenCount;
        if (dbc_safeCastus(&tokenCount, stream->tokens.count)) { return &defaultToken; }

        ssize_t remain = dbc_satSubss(tokenCount, stream->pos);

        if (remain != 0 && remain >= required) {
            size_t index = dist >= 0 ? stream->pos + required : stream->pos - required;
            DBCCToken* tok = dbc_ctokensAt(&stream->tokens, index);
            DBC_ASSERT(tok, "Logic error, stream has invalid token entry");

            return tok;
        }
        else {
            required = dbc_satSubss(required, remain);
            idx--;
        }
    }

    return &defaultToken;
}

ErrorCode __dbc_ctokWeftExtend(void* w, const DBCCTokenArray* tokens) {
    DBC_ASSERT(w && tokens, "Illegal params");

    DBCCTokenWeft* weft = w;

    ErrorCode code;

    if (weft->count == 0) {
        if (!weft->a) { return ERR_NO_ALLOCATOR; }

        if (weft->count >= weft->cap) {
            size_t tgt = weft->cap == 0 ? 10 : weft->cap * 2;
            void* newm = dbc_allocOrResize(
                weft->a,
                weft->streams,
                weft->cap * sizeof(*weft->streams),
                tgt * sizeof(*weft->streams)
            );

            if (!newm) { return ERR_ALLOC_FAIL; }

            weft->streams = newm;
            weft->cap = tgt;
        }

        DBCCTokenStream stream = dbc_ctokenStreamInit(weft->a);
        if ((code = dbc_ctokensExtend(&stream.tokens, tokens))) {
            dbc_ctokenStreamDeinit(&stream);
            return code;
        }

        weft->streams[weft->count++] = stream;
        return ERR_SUCCESS;
    }
    else {
        DBCCTokenStream* stream = &weft->streams[weft->count - 1];
        DBC_ASSERT(stream, "No stream to extend");

        return dbc_ctokensExtend(&stream->tokens, tokens);
    }
}

ErrorCode __dbc_ctokWeftInterleave(void* w, DBCCTokenArray* tokens) {
    DBC_ASSERT(w && tokens, "Illegal params");

    DBCCTokenWeft* weft = w;
    if (!weft->a) { return ERR_NO_ALLOCATOR; }

    if (weft->count >= weft->cap) {
        size_t tgt = weft->cap == 0 ? 10 : weft->cap * 2;
        void* newm = dbc_allocOrResize(
            weft->a,
            weft->streams,
            weft->cap * sizeof(*weft->streams),
            tgt * sizeof(*weft->streams)
        );

        if (!newm) { return ERR_ALLOC_FAIL; }

        weft->streams = newm;
        weft->cap = tgt;
    }

    DBCCTokenStream stream = dbc_ctokenStreamInit(weft->a);
    stream.tokens = *tokens;
    memset(tokens, 0, sizeof(*tokens));

    weft->streams[weft->count++] = stream;

    return ERR_SUCCESS;
}

void dbc_ctokWeftDeinit(DBCCTokenWeft* weft) {
    DBC_ASSERT(weft, "Illegal params");

    if (!weft->a) { return; }

    dbc_ctokWeftClear(weft);
    dbc_free(weft->a, weft->streams);
}

void dbc_ctokWeftClear(DBCCTokenWeft* weft) {
    DBC_ASSERT(weft, "Illegal params");

    for(size_t i = 0; i < weft->count; i++) {
        dbc_ctokensDeinit(&weft->streams[i].tokens);
    }

    weft->count = 0;
}
















void dbc_cmacroDeinit(DBCCMacro* macro) {
    DBC_ASSERT(macro, "Illegal params");

    dbc_ctokensDeinit(&macro->body);
    dbc_ctokensDeinit(&macro->arguments);
    memset(macro, 0, sizeof(*macro));
}

ErrorCode dbc_cmacroArrAppend(DBCCMacroArray* arr, DBCCMacro* macro) {
    PARAM_CHECK(arr && macro, return ERR_ILLEGAL_PARAMS; );
    DBC_ASSERT(macro->identifier, "Illegal macro struct - must have at least identifier");

    if (arr->count >= arr->cap) {
        if (!arr->a) { return ERR_NO_ALLOCATOR; }

        size_t tgt = arr->cap == 0 ? 10 : arr->cap * 2;
        void* newm = dbc_allocOrResize(
            arr->a,
            arr->macros,
            arr->cap * sizeof(*arr->macros),
            tgt * sizeof(*arr->macros)
        );

        if (!newm) { return ERR_ALLOC_FAIL; }

        arr->cap = tgt;
        arr->macros = newm;
    }

    arr->macros[arr->count++] = *macro;
    return ERR_SUCCESS;
}

static void __dbc_swapMacros(DBCCMacro* m1, DBCCMacro* m2) {
    DBC_ASSERT(m1 && m2, "Illegal params");
    DBCCMacro temp = *m1;
    *m1 = *m2;
    *m2 = temp;
}

void dbc_cmacroArrErase(DBCCMacroArray* arr, const char* identifier) {
    DBC_ASSERT(arr && identifier, "Illegal params");
    if (arr->count == 0) { return; }

    for(size_t i = 0; i < arr->count; i++) {
        if (dbc_strequal(identifier, arr->macros[i].identifier->content)) {
            __dbc_swapMacros(&arr->macros[i], &arr->macros[arr->count - 1]);
            dbc_cmacroDeinit(&arr->macros[arr->count - 1]);
            arr->count--;
            return;
        }
    }
}

DBCCMacro* dbc_cmacroArrAt(DBCCMacroArray* arr, const char* identifier) {
    DBC_ASSERT(arr && identifier, "Illegal params");

    for(size_t i = 0; i < arr->count; i++) {
        if (dbc_strequal(identifier, arr->macros[i].identifier->content)) {
            return &arr->macros[i];
        }
    }

    return NULL;
}

void dbc_cmacroArrDeinit(DBCCMacroArray* arr) {
    if (!arr || !arr->a) { return; }

    dbc_cmacroArrClear(arr);
    dbc_free(arr->a, arr->macros);
    memset(arr, 0, sizeof(*arr));
}

void dbc_cmacroArrClear(DBCCMacroArray* arr) {
    for(size_t i = 0; i < arr->count; i++) {
        dbc_cmacroDeinit(&arr->macros[i]);
    }

    arr->count = 0;
}

bool dbc_cmacroArrContains(DBCCMacroArray* arr, const DBCCToken* identifier) {
    for(size_t i = 0; i < arr->count; i++) {
        if (dbc_strequal(arr->macros[i].identifier->content, identifier->content)) {
            return true;
        }
    }

    return false;
}

void dbc_cmacroExpDeinit(DBCCMacroExpansion* exp) {
    dbc_ctokensDeinit(&exp->initial.tokens);
    dbc_ctokensDeinit(&exp->final.tokens);
    memset(exp, 0, sizeof(*exp));
}


ErrorCode dbc_cmacroExpArrPush(DBCCMacroExpansionArray* array, const DBCCToken* identifier, DBCCMacroExpansion** expOut) {
    PARAM_CHECK(array && identifier && expOut, return ERR_ILLEGAL_PARAMS; );

    if (array->count >= array->cap) {
        if (!array->a) { return ERR_NO_ALLOCATOR; }

        size_t tgt = array->cap == 0 ? 10 : array->cap * 2;
        void* newm = dbc_allocOrResize(
            array->a,
            array->expansions,
            array->cap * sizeof(*array->expansions),
            tgt * sizeof(*array->expansions)
        );

        if (!newm) { return ERR_ALLOC_FAIL; }

        array->cap = tgt;
        array->expansions = newm;
    }

    DBCCMacroExpansion* exp = &array->expansions[array->count++];
    *exp = dbc_cmacroExpInit(identifier, array->a);

    *expOut = exp;
    return ERR_SUCCESS;
}

void dbc_cmacroExpArrPop(DBCCMacroExpansionArray* array) {
    if (!array || array->count == 0) { return; }

    DBCCMacroExpansion* exp = &array->expansions[array->count - 1];
    dbc_cmacroExpDeinit(exp);
    array->count--;
}

void dbc_cmacroExpArrDeinit(DBCCMacroExpansionArray* array) {
    while(array->count) { dbc_cmacroExpArrPop(array); }
    DBCAllocator* a = array->a;
    memset(array, 0, sizeof(*array));
    dbc_free(a, array->expansions);
}






#define dbc_cpreTransitionNow(pre, state) dbc_cpreQueueState(pre, state); dbc_cpreTransition(pre)
#define dbc_cpreAllStates(pre, state) for(size_t i = 0; i < arraylen(pre->states); i++) { pre->states[i] = state; }


static ErrorCode dbc_cpreError(DBCCPreprocessor* pre, ErrorCode code, const char* msg, ...) {
    va_list args;
    va_start(args, msg);

    DBC_SCRATCH_PUSH();
    strbuf buf = dbc_strbufInit(dbc_scratchAllocator());
    dbc_vstrbufFormat(&buf, msg, &args);

    va_end(args);

    dbc_cpreAllStates(pre, DBC_CPRE_HALT);
    DBCCToken* tok =  pre->input->peek(pre->input, 0);
    DBCCError* err = __dbc_ccompilerMakeError(pre->compiler, DBC_CERR_PRE, dbc_strviewFrom(&buf));
    if (err) {
        err->col = tok->col;
        err->line = tok->line;
        err->file = __dbc_ccompilerPathFor(pre->compiler, tok->fileid);
    }

    DBC_SCRATCH_POP();
    return pre->code ? pre->code : (pre->code = code);
}

/*
static bool dbc_ctokenIsPreproOperator(const DBCCToken* token) {
    static const DBCCTokenType types[] = {
        DBC_CTOK_PLUS, DBC_CTOK_MINUS, DBC_CTOK_ASTERISK, DBC_CTOK_DIV,
        DBC_CTOK_LESS, DBC_CTOK_GREATER, DBC_CTOK_LEQUAL, DBC_CTOK_GEQUAL,
        DBC_CTOK_LNOT, DBC_CTOK_LAND, DBC_CTOK_LOR,
        DBC_CTOK_IDENTIFIER
    };

    for(size_t i = 0; i < arraylen(types); i++) {
        if (token->type == types[i]) {
            return types[i] == DBC_CTOK_IDENTIFIER ? dbc_strequal(token->content, "defined") : true;
        }
    }

    return false;
}

*/

static inline bool dbc_cpreBranchState(DBCCPreprocessor* pre) {
    DBC_ASSERT(pre, "Invalid preprocessor");
    return pre->branchCount == 0 ? true : pre->branches[pre->branchCount - 1].active;
}

static inline bool dbc_cpreBranchAny(DBCCPreprocessor* pre) {
    DBC_ASSERT(pre, "Invalid preprocessor");
    return pre->branchCount == 0 ? true : pre->branches[pre->branchCount - 1].any;
}

static inline ErrorCode dbc_cpreBranchPush(DBCCPreprocessor* pre, bool state) {
    DBCCPreproBranchState bstate = {
        .active = state,
        .any = state
    };

    if (pre->branchCount >= pre->branchCap) {
        size_t tgt = pre->branchCap == 0 ? 10 : pre->branchCap * 2;
        void* newm = dbc_allocOrResize(
            pre->a,
            pre->branches,
            pre->branchCap * sizeof(*pre->branches),
            tgt * sizeof(*pre->branches)
        );

        if (!newm) {
            return dbc_cpreError(pre, ERR_ALLOC_FAIL, "Failed to resize preprocessor branch stack");
        }

        pre->branches = newm;
        pre->branchCap = tgt;
    }

    pre->branches[pre->branchCount++] = bstate;
    return ERR_SUCCESS;
}

static inline void dbc_cpreBranchPop(DBCCPreprocessor* pre) {
    DBC_ASSERT(pre->branchCount, "Tried to pop a non-existant branch")
    pre->branchCount--;
}

static ErrorCode dbc_cpreQueueState(DBCCPreprocessor* pre, DBCCPreproState state) {
    if (pre->stateCount >= arraylen(pre->states)) {
        return dbc_cpreError(pre, ERR_INSUFFICIENT_SPACE, "State queue overflow");
    }

    pre->states[pre->stateCount++] = state;
    return ERR_SUCCESS;
}

static void dbc_cpreTransition(DBCCPreprocessor* pre) {
    for(size_t i = 0; i < arraylen(pre->states) - 1; i++) { pre->states[i] = pre->states[i + 1]; }

    if (pre->stateCount > 0) {
        pre->states[pre->stateCount - 1] = DBC_CPRE_HALT;
        pre->stateCount--;
    }

    pre->loops = 0;
}

typedef struct {
    DBCCPreprocessor* pre;
    DBCCTokenSource* input;
    DBCCTokenArray* output;
    bool evalAsCondition;
} DBCCPreproExpansionContext;

static ErrorCode dbc_cpreExpandRecursive(DBCCPreproExpansionContext* ctx);
static ErrorCode dbc_cpreExpand(DBCCPreproExpansionContext* ctx);
static ErrorCode dbc_cpreExpandParametric(DBCCPreproExpansionContext* ctx);
static ErrorCode dbc_cpreExpandMacro(DBCCPreproExpansionContext* ctx, DBCCMacro* macro);

static ErrorCode dbc_cpreExpandUndefined(DBCCPreproExpansionContext* ctx) {
    DBCCToken* tok = ctx->input->peek(ctx->input, 0);
    ctx->input->discard(ctx->input, 1);

    // In the non-conditional case, emit and move on
    if (!ctx->evalAsCondition) {
        DBCCToken* cpy = dbc_ctokenDup(tok);
        cpy->expandedFrom = tok;
        return dbc_ctokensAppend(ctx->output, cpy);
    }

    // In the conditional case, there may be arguments to swallow
    DBCCToken* following = ctx->input->peek(ctx->input, 0);
    if (following->type == DBC_CTOK_LPAREN) {
        size_t parenDepth = 0;

        do {
            if (following->type == DBC_CTOK_LPAREN) { parenDepth++; }
            else if (following->type == DBC_CTOK_RPAREN) { parenDepth--; }

            ctx->input->discard(ctx->input, 1);
            following = ctx->input->peek(ctx->input, 0);
        } while (parenDepth != 0 && following->type != DBC_CTOK_INVALID);
    }

    DBCCTokenInfo zeroInfo = {
        .type = DBC_CTOK_DECNUMBER,
        .content = dbc_sv("0"),
        .expandedFrom = tok
    };

    DBCCToken* zero = dbc_ctokenCreate(tok->a, &zeroInfo);
    if (!zero) {
        return dbc_cpreError(ctx->pre, ERR_ALLOC_FAIL, "Failed to allocate zero token");
    }

    return dbc_ctokensAppend(ctx->output, zero);
}

static ErrorCode dbc_cpreExpandParametric(DBCCPreproExpansionContext* ctx) {
    ErrorCode code = ERR_SUCCESS;

    DBCCToken* tok = ctx->input->peek(ctx->input, 0);
    DBCCMacro* macro = dbc_cmacroArrAt(&ctx->pre->macros, tok->content->data);

    if (!macro) { return dbc_cpreExpandUndefined(ctx); }

    ctx->input->discard(ctx->input, 1);
    while(dbc_ctokenIsNLBWS(ctx->input->peek(ctx->input, 0))) {
        ctx->input->discard(ctx->input, 1);
    }

    if (ctx->input->peek(ctx->input, 0)->type != DBC_CTOK_LPAREN) {
        return dbc_cpreError(ctx->pre, ERR_PARSE_FAIL, "Parametric {str*} expected arguments, did not find any", macro->identifier->content);
    }

    size_t parenDepth = 0;
    DBCCToken* cur = ctx->input->peek(ctx->input, 0);

    DBC_SCRATCH_PUSH();
    size_t count = 0, cap = 0;
    DBCCTokenArray* arguments = NULL;

    DBCCTokenArray argumentBuffer = dbc_ctokensInit(dbc_scratchAllocator());

    do {
        if (cur->type == DBC_CTOK_LPAREN) {
            parenDepth++;
            ctx->input->discard(ctx->input, 1);
        }
        else if (cur->type == DBC_CTOK_RPAREN) {
            parenDepth--;
            ctx->input->discard(ctx->input, 1);

            if (parenDepth == 0 && argumentBuffer.count > 0) {
                if (count >= cap) {
                    dbc_vecExpand(dbc_scratchAllocator(), arguments, cap) else {
                        code = dbc_cpreError(ctx->pre, ERR_ALLOC_FAIL, "Failed to expand temporary array of arrays of argument tokens");
                        goto fail;
                    }
                }

                arguments[count++] = argumentBuffer;
            }
        }
        else if (cur->type == DBC_CTOK_COMMA) {
            if (argumentBuffer.count == 0) {
                code = dbc_cpreError(ctx->pre, ERR_PARSE_FAIL, "Comma in macro arguments does not separate arguments");
            }

            if (count >= cap) {
                dbc_vecExpand(dbc_scratchAllocator(), arguments, cap) else {
                    code = dbc_cpreError(ctx->pre, ERR_ALLOC_FAIL, "Failed to expand temporary array of arrays of argument tokens");
                    goto fail;
                }
            }

            arguments[count++] = argumentBuffer;
            argumentBuffer = dbc_ctokensInit(dbc_scratchAllocator());

            ctx->input->discard(ctx->input, 1);
        }
        else {
            DBCCMacro* childMacro = dbc_cmacroArrAt(&ctx->pre->macros, cur->content->data);

            if (!childMacro) {
                try(dbc_ctokensAppend(&argumentBuffer, cur)) {
                    dbc_cpreError(ctx->pre, code, "Failed to append token to argument buffer");
                    goto fail;
                }

                ctx->input->discard(ctx->input, 1);
            }
            else {
                DBCCPreproExpansionContext childMacroContext = *ctx;
                childMacroContext.output = &argumentBuffer;

                try(dbc_cpreExpandMacro(&childMacroContext, childMacro)) {
                    dbc_cpreError(ctx->pre, code, "Failed to expand macro {str*} inside arguments for macro {str*}", childMacro->identifier->content, macro->identifier->content);
                }
            }
        }

        cur = ctx->input->peek(ctx->input, 0);
    } while(parenDepth != 0 && cur->type != DBC_CTOK_INVALID);

    if (count != macro->arguments.count && !macro->vararg) {
        code = dbc_cpreError(ctx->pre, ERR_PARSE_FAIL, "Macro {str*} expected {size_t} arguments, got {size_t}", macro->identifier->content, macro->body.count, count);
        goto fail;
    }

    for(ssize_t i = 0; i < macro->body.count; i++) {
        DBCCToken* bodyToken = dbc_ctokensAt(&macro->body, i);
        ssize_t argumentID = -1;

        for(ssize_t j = 0; j < macro->arguments.count && bodyToken->type == DBC_CTOK_IDENTIFIER; j++) {
            DBCCToken* argToken = dbc_ctokensAt(&macro->arguments, j);
            if (dbc_strequal(bodyToken->content, argToken->content)) {
                argumentID = j;
                break;
            }
        }

        if (argumentID == -1) {
            if (dbc_strequal(bodyToken->content, "__VA_ARGS__")) {
                for(size_t j = macro->arguments.count; j < count; j++) {
                    try(dbc_ctokensExtend(ctx->output, &arguments[j])) {
                        code = dbc_cpreError(ctx->pre, code, "Failed to append argument token list to output");
                        goto fail;
                    }

                    if (j != count - 1) {
                        DBCCTokenInfo commaInfo = {
                            .type = DBC_CTOK_COMMA,
                            .content = dbc_sv(","),
                            .expandedFrom = macro->identifier
                        };

                        DBCCToken* comma = dbc_ctokenCreate(tok->a, &commaInfo);
                        if (!comma) {
                            code = dbc_cpreError(ctx->pre, ERR_ALLOC_FAIL, "Failed to allocate comma token");
                            goto fail;
                        }

                        try(dbc_ctokensAppend(ctx->output, comma)) {
                            code = dbc_cpreError(ctx->pre, code, "Failed to append comma token to output");
                            goto fail;
                        }
                    }
                }
            }
            else if (dbc_strequal(bodyToken->content, "__VA_OPT__")) {
                bool hasva = count > macro->arguments.count;
                size_t parenDepth = 0;

                i++;
                while(i < macro->body.count && dbc_ctokenIsNLBWS(macro->body.tokens[i])) {
                    i++;
                }

                if (i == macro->body.count || macro->body.tokens[i]->type != DBC_CTOK_LPAREN) {
                    code = dbc_cpreError(ctx->pre, ERR_PARSE_FAIL, "__VA_OPT__ must be followed by ()");
                    goto fail;
                }

                do {
                    DBCCToken* cur = macro->body.tokens[i];

                    if (cur->type == DBC_CTOK_LPAREN) {
                        if (parenDepth > 0 && hasva) {
                            try(dbc_ctokensAppend(ctx->output, cur)) {
                                dbc_cpreError(ctx->pre, code, "Failed to append VA_OPT token to output");
                                goto fail;
                            }
                        }

                        parenDepth++;
                    }
                    else if(cur->type == DBC_CTOK_RPAREN) {
                        parenDepth--;

                        if (parenDepth > 0 && hasva) {
                            try(dbc_ctokensAppend(ctx->output, cur)) {
                                dbc_cpreError(ctx->pre, code, "Failed to append VA_OPT token to output");
                                goto fail;
                            }
                        }
                    }
                    else if (hasva) {
                        try(dbc_ctokensAppend(ctx->output, cur)) {
                            dbc_cpreError(ctx->pre, code, "Failed to append VA_OPT token to output");
                            goto fail;
                        }
                    }

                    i++;
                } while(parenDepth != 0 && i < macro->body.count);
            }
            else {
                try(dbc_ctokensAppend(ctx->output, bodyToken)) {
                    dbc_cpreError(ctx->pre, code, "Failed to append body token to output");
                    goto fail;
                }
            }

            continue;
        }

        try(dbc_ctokensExtend(ctx->output, &arguments[argumentID])) {
            dbc_cpreError(ctx->pre, code, "Failed to append argument token list to output");
            goto fail;
        }
    }

fail:
    DBC_SCRATCH_POP();
    return code;
}

static ErrorCode dbc_cpreExpandMacro(DBCCPreproExpansionContext* ctx, DBCCMacro* macro) {
    ErrorCode code = ERR_SUCCESS;
    DBCCToken* tok = ctx->input->peek(ctx->input, 0);

    DBCCMacroExpansion* expansion = NULL;
    try(dbc_cmacroExpArrPush(&ctx->pre->expansion, tok, &expansion)) {
        return dbc_cpreError(ctx->pre, code, "Failed to create macro expansion on the expansion stack");
    }

    if (macro->arguments.count == 0 && !macro->vararg) { // A simple define, no parameters
        try(dbc_ctokensExtend(&expansion->initial.tokens, &macro->body)) {
            dbc_cmacroExpArrPop(&ctx->pre->expansion);
            return dbc_cpreError(ctx->pre, code, "Failed to append macro body");
        }

        ctx->input->discard(ctx->input, 1);
    }
    else {
        DBCCPreproExpansionContext macroContext = *ctx;
        macroContext.output = &expansion->initial.tokens;

        try(dbc_cpreExpandParametric(&macroContext)) {
            dbc_cmacroExpArrPop(&ctx->pre->expansion);
            return dbc_cpreError(ctx->pre, code, "Failed to append macro body");
        }
    }

    DBCCPreproExpansionContext recursiveContext = *ctx;
    recursiveContext.input = (DBCCTokenSource*)&expansion->initial;
    recursiveContext.output = &expansion->final.tokens;

    try(dbc_cpreExpandRecursive(&recursiveContext)) {
        dbc_cmacroExpArrPop(&ctx->pre->expansion);
        return dbc_cpreError(ctx->pre, code, "Failed to recursively expand macro: {str*}", macro->identifier->content);
    }

    try(dbc_ctokensExtend(ctx->output, &expansion->final.tokens)) {
        dbc_cmacroExpArrPop(&ctx->pre->expansion);
        return dbc_cpreError(ctx->pre, code, "Failed to append token expansion");
    }

    dbc_cmacroExpArrPop(&ctx->pre->expansion);

    return code;
}

static ErrorCode dbc_cpreExpandRecursive(DBCCPreproExpansionContext* ctx) {
    ErrorCode code = ERR_SUCCESS;

    if (ctx->pre->expansion.count >= ctx->pre->config.maxStackDepth) {
        return dbc_cpreError(ctx->pre, ERR_STACK_OVERFLOW, "Expansion stack overflow");
    }

    size_t hashCount = 0;
    while(true) { // process the entire input
        DBCCToken* tok = ctx->input->peek(ctx->input, 0);

        if (tok->type == DBC_CTOK_INVALID) {
            break;
        }
        else if (tok->type == DBC_CTOK_HASH) {
            if (++hashCount > 2) {
                return dbc_cpreError(ctx->pre, ERR_PARSE_FAIL, "More than two sequential hashes in preprocessor statement");
            }

            ctx->input->discard(ctx->input, 1);
            continue;
        }

        if (hashCount == 1) { // handle stringification
            if (dbc_ctokenIsNLBWS(tok)) {
                ctx->input->discard(ctx->input, 1);
                continue;
            }
            else if (tok->type == DBC_CTOK_NEWLINE) {
                return dbc_cpreError(ctx->pre, ERR_PARSE_FAIL, "Hash not followed by identifier");
            }

            DBCCTokenInfo stringInfo = {
                .type = DBC_CTOK_STRINGLIT,
                .expandedFrom = tok,
                .content = dbc_strviewFrom(tok->content)
            };

            DBCCToken* stringlit = dbc_ctokenCreate(tok->a, &stringInfo);
            if (!stringlit) {
                return dbc_cpreError(ctx->pre, ERR_ALLOC_FAIL, "Failed to allocate string literal for stringification");
            }

            try(dbc_ctokensAppend(ctx->output, stringlit)) {
                return dbc_cpreError(ctx->pre, code, "Failed to append string literal token");
            }

            hashCount = 0;
            ctx->input->discard(ctx->input, 1);
            continue;
        }
        else if (hashCount == 2) { // handle token concatenation
            // TODO: some day, figure out a better way to determine the validity of the token/its type
            if (dbc_ctokenIsNLBWS(tok)) {
                ctx->input->discard(ctx->input, 1);
                continue;
            }
            else if (tok->type == DBC_CTOK_NEWLINE) {
                return dbc_cpreError(ctx->pre, ERR_PARSE_FAIL, "Hash not followed by identifier");
            }

            DBCCToken* top = dbc_ctokensAt(ctx->output, ctx->output->count - 1);
            if (top->type == DBC_CTOK_INVALID) {
                return dbc_cpreError(ctx->pre, ERR_PARSE_FAIL, "Token pasting with no preceding token");
            }

            dbc_ctokensPop(ctx->output);

            DBC_SCRATCH_PUSH();
            strbuf concatbuf = dbc_strbufInit(dbc_scratchAllocator());
            try(dbc_strbufAppend(&concatbuf, top->content)) {
                DBC_SCRATCH_POP();
                return dbc_cpreError(ctx->pre, code, "Failed to append token content to buffer");
            }
            try(dbc_strbufAppend(&concatbuf, tok->content)) {
                DBC_SCRATCH_POP();
                return dbc_cpreError(ctx->pre, code, "Failed to append token content to buffer");
            }

            DBCCTokenInfo concatInfo = {
                .type = top->type,
                .expandedFrom = tok,
                .content = dbc_strviewFrom(&concatbuf)
            };

            DBCCToken* concat = dbc_ctokenCreate(tok->a, &concatInfo);
            if (!concat) {
                DBC_SCRATCH_POP();
                return dbc_cpreError(ctx->pre, ERR_ALLOC_FAIL, "Failed to allocate string literal for stringification");
            }

            try(dbc_ctokensAppend(ctx->output, concat)) {
                DBC_SCRATCH_POP();
                return dbc_cpreError(ctx->pre, code, "Failed to append concat token");
            }

            DBC_SCRATCH_POP();
            hashCount = 0;
            ctx->input->discard(ctx->input, 1);
            continue;
        }

        if (tok->type != DBC_CTOK_IDENTIFIER) {
            try(dbc_ctokensAppend(ctx->output, tok)) {
                return dbc_cpreError(ctx->pre, code, "Failed to append token");
            }

            ctx->input->discard(ctx->input, 1);
            continue;
        }

        DBCCMacro* macro = dbc_cmacroArrAt(&ctx->pre->macros, tok->content->data);
        if (!macro) {
            try(dbc_cpreExpandUndefined(ctx)) {
                return dbc_cpreError(ctx->pre, code, "Failed to expand undefined macro");
            }

            continue;
        }

        bool alreadyExpanded = false;
        for(size_t i = 0; i < ctx->pre->expansion.count; i++) {
            if (dbc_strequal(macro->identifier->content, ctx->pre->expansion.expansions[i].identifier->content)) {
                alreadyExpanded = true;
                break;
            }
        }

        if (alreadyExpanded) {
            DBC_WARN("Already expanded macro, skipping: {str*}", macro->identifier->content);
            try(dbc_ctokensAppend(ctx->output, tok)) {
                return dbc_cpreError(ctx->pre, code, "Failed to append token");
            }
        }
        else {
            try(dbc_cpreExpandMacro(ctx, macro)) {
                return dbc_cpreError(ctx->pre, code, "Failed to expand macro: {str*}", macro->identifier->content);
            }
        }
    }

    return code;
}

// Initial case: called by the preprocessor when a known macro is hit
static ErrorCode dbc_cpreExpand(DBCCPreproExpansionContext* ctx) {
    ErrorCode code = ERR_SUCCESS;

    if (ctx->pre->expansion.count >= ctx->pre->config.maxStackDepth) {
        return dbc_cpreError(ctx->pre, ERR_STACK_OVERFLOW, "Expansion stack overflow");
    }

    DBCCToken* tok = ctx->input->peek(ctx->input, 0);
    DBCCMacro* macro = dbc_cmacroArrAt(&ctx->pre->macros, tok->content->data);

    if (!macro) {
        return dbc_cpreExpandUndefined(ctx);
    }

    if (macro->isParametric) {
        DBCCToken* possibleLparen;

        ssize_t dist = 0;
        do {
            dist++;
            possibleLparen = ctx->input->peek(ctx->input, dist);
        } while(dbc_ctokenIsNLBWS(possibleLparen));

        if (possibleLparen->type != DBC_CTOK_LPAREN) {
            return dbc_cpreExpandUndefined(ctx);
        }
    }

    try(dbc_cpreExpandMacro(ctx, macro)) {
        return dbc_cpreError(ctx->pre, code, "Failed to expand macro: {str*}", macro->identifier->content);
    }

    DBC_ASSERT(ctx->pre->expansion.count == 0, "Expansions remain on the expansion stack");
    return code;
}


/*
Grammar
Expression    -> LogicalOr
LogicalOr     -> LogicalAnd ("||" LogicalAnd)*
LogicalAnd    -> BitwiseOr ("&&" BitwiseOr)*
BitwiseOr     -> BitwiseXor ("|" BitwiseXor)*
BitwiseXor    -> BitwiseAnd ("^" BitwiseAnd)*
BitwiseAnd    -> Equality ("&" Equality)*
Equality      -> Comparison (("==" | "!=") Comparison)*
Comparison    -> BitShift (("<" | ">" | "<=" | ">=") BitShift)*
BitShift      -> Term (("<<" | ">>") Term)*
Term          -> Factor (("+" | "-") Factor)*
Factor        -> Unary (("*" | "/" | "%") Unary)*
Unary         -> ("!" | "~" | "-" | "+") Unary | Primary
Primary       -> Number | "defined" "(" Identifier ")"
              | "defined" Identifier | "(" Expression ")"
*/

int64_t parseExpression(DBCCPreprocessor* pre, DBCCTokenSource* src);
int64_t parsePrimary(DBCCPreprocessor* pre, DBCCTokenSource* src) {
    DBCCToken* tok = src->peek(src, 0);

    if (tok->type == DBC_CTOK_DECNUMBER) {
        DBCOptNumberParse oparse = dbc_strToI64(dbc_strviewFrom(tok->content));
        if (!oparse.valid) {
            dbc_cpreError(pre, oparse.code, "Failed to parse number");
            return 0;
        }

        src->discard(src, 1);
        return oparse.value.i64;
    }
    else if (tok->type == DBC_CTOK_IDENTIFIER) {
        if (!dbc_strequal(tok->content, "defined")) {
            dbc_cpreError(pre, ERR_PARSE_FAIL, "Unexpanded macro in expression: {str*}", tok->content);
        }

        bool isDefined = false;

        bool hadLparen = false;
        src->discard(src, 1);
        if (src->peek(src, 0)->type == DBC_CTOK_LPAREN) { src->discard(src, 1); hadLparen = true; }

        DBCCToken* ident = src->peek(src, 0);
        if (ident->type != DBC_CTOK_IDENTIFIER) {
            dbc_cpreError(pre, ERR_PARSE_FAIL, "defined expression should be identifier, got {str*}", ident->content);
        }

        src->discard(src, 1);

        for(size_t i = 0; i < pre->macros.count; i++) {
            if (dbc_strequal(pre->macros.macros[i].identifier->content, ident->content)) {
                isDefined = true;
                break;
            }
        }

        if (hadLparen) {
            if (src->peek(src, 0)->type != DBC_CTOK_RPAREN) {
                dbc_cpreError(pre, ERR_PARSE_FAIL, "Defined expression doesn't have closing parentheses");
                return 0;
            }

            src->discard(src, 1);
        }

        return isDefined ? 1 : 0;
    }
    else if (tok->type == DBC_CTOK_LPAREN) {
        src->discard(src, 1);
        int64_t expr = parseExpression(pre, src);
        if (src->peek(src, 0)->type != DBC_CTOK_RPAREN) {
            dbc_cpreError(pre, ERR_PARSE_FAIL, "Preprocessor conditional expression doesn't have closing parentheses");
            return 0;
        }

        src->discard(src, 1);
        return expr;
    }
    else {
        while(src->peek(src, 0)->type != DBC_CTOK_INVALID) { src->discard(src, 1); }
        dbc_cpreError(pre, ERR_PARSE_FAIL, "Failed to parse token in preprocessor conditional expression: {str*}", tok->content);
        return 0;
    }
}

int64_t parseUnary(DBCCPreprocessor* pre, DBCCTokenSource* src) {
    DBCCToken* tok = src->peek(src, 0);

    DBCCTokenType anyof[] = {
        DBC_CTOK_LNOT,
        DBC_CTOK_BNOT,
        DBC_CTOK_MINUS,
        DBC_CTOK_PLUS
    };

    bool matches = false;
    dbc_matches(tok->type, anyof, matches);

    if (matches) {
        src->discard(src, 1);
        int64_t value = parseUnary(pre, src);

        switch(tok->type) {
            case DBC_CTOK_LNOT: return !value;
            case DBC_CTOK_BNOT: return ~value;
            case DBC_CTOK_MINUS: return -value;
            case DBC_CTOK_PLUS: return value;
        }
    }
    else {
        return parsePrimary(pre, src);
    }

    return 0;
}

int64_t parseFactor(DBCCPreprocessor* pre, DBCCTokenSource* src) {
    int64_t result = parseUnary(pre, src);

    DBCCToken* tok = src->peek(src, 0);

    DBCCTokenType anyof[] = {
        DBC_CTOK_ASTERISK,
        DBC_CTOK_DIV,
        DBC_CTOK_MOD,
    };

    bool matches = false;
    dbc_matches(tok->type, anyof, matches);

    while(matches) {
        src->discard(src, 1);
        int64_t other = parseUnary(pre, src);

        switch(tok->type) {
            case DBC_CTOK_ASTERISK: result = result * other; break;
            case DBC_CTOK_DIV: result = result / other; break;
            case DBC_CTOK_MOD: result = result % other; break;
        }

        tok = src->peek(src, 0);
        dbc_matches(tok->type, anyof, matches);
    }

    return result;
}

int64_t parseTerm(DBCCPreprocessor* pre, DBCCTokenSource* src) {
    int64_t result = parseFactor(pre, src);

    DBCCToken* tok = src->peek(src, 0);
    while(tok->type == DBC_CTOK_PLUS || tok->type == DBC_CTOK_MINUS) {
        src->discard(src, 1);
        int64_t other = parseFactor(pre, src);

        if (tok->type == DBC_CTOK_PLUS) {
            result = result + other;
        }
        else {
            result = result - other;
        }

        tok = src->peek(src, 0);
    }

    return result;
}

int64_t parseBitshift(DBCCPreprocessor* pre, DBCCTokenSource* src) {
    int64_t result = parseTerm(pre, src);

    DBCCToken* tok = src->peek(src, 0);
    while(tok->type == DBC_CTOK_LSHIFT || tok->type == DBC_CTOK_RSHIFT) {
        src->discard(src, 1);
        int64_t other = parseTerm(pre, src);

        if (tok->type == DBC_CTOK_LSHIFT) {
            result = result << other;
        }
        else {
            result = result >> other;
        }

        tok = src->peek(src, 0);
    }

    return result;
}

int64_t parseComparison(DBCCPreprocessor* pre, DBCCTokenSource* src) {
    int64_t result = parseBitshift(pre, src);

    DBCCToken* tok = src->peek(src, 0);

    DBCCTokenType anyof[] = {
        DBC_CTOK_LESS,
        DBC_CTOK_GREATER,
        DBC_CTOK_LEQUAL,
        DBC_CTOK_GEQUAL
    };

    bool matches = false;
    dbc_matches(tok->type, anyof, matches);

    while(matches) {
        src->discard(src, 1);
        int64_t other = parseBitshift(pre, src);

        switch(tok->type) {
            case DBC_CTOK_LESS: result = result < other; break;
            case DBC_CTOK_GREATER: result = result > other; break;
            case DBC_CTOK_LEQUAL: result = result <= other; break;
            case DBC_CTOK_GEQUAL: result = result >= other; break;
        }

        tok = src->peek(src, 0);
        dbc_matches(tok->type, anyof, matches);
    }

    return result;
}

int64_t parseEquality(DBCCPreprocessor* pre, DBCCTokenSource* src) {
    int64_t result = parseComparison(pre, src);

    DBCCToken* tok = src->peek(src, 0);
    while(tok->type == DBC_CTOK_EQUAL || tok->type == DBC_CTOK_NEQUAL) {
        src->discard(src, 1);
        int64_t other = parseComparison(pre, src);

        if (tok->type == DBC_CTOK_EQUAL) {
            result = result == other;
        }
        else {
            result = result != other;
        }

        tok = src->peek(src, 0);
    }

    return result;
}

int64_t parseBitwiseAnd(DBCCPreprocessor* pre, DBCCTokenSource* src) {
    int64_t result = parseEquality(pre, src);

    while(src->peek(src, 0)->type == DBC_CTOK_AMPERSAND) {
        src->discard(src, 1);
        int64_t other = parseEquality(pre, src);
        result = result & other;
    }

    return result;
}

int64_t parseBitwiseXor(DBCCPreprocessor* pre, DBCCTokenSource* src) {
    int64_t result = parseBitwiseAnd(pre, src);

    while(src->peek(src, 0)->type == DBC_CTOK_BXOR) {
        src->discard(src, 1);
        int64_t other = parseBitwiseAnd(pre, src);
        result = result ^ other;
    }

    return result;
}

int64_t parseBitwiseOr(DBCCPreprocessor* pre, DBCCTokenSource* src) {
    int64_t result = parseBitwiseXor(pre, src);

    while(src->peek(src, 0)->type == DBC_CTOK_BOR) {
        src->discard(src, 1);
        int64_t other = parseBitwiseXor(pre, src);
        result = result | other;
    }

    return result;
}

int64_t parseLogicalAnd(DBCCPreprocessor* pre, DBCCTokenSource* src) {
    int64_t result = parseBitwiseOr(pre, src);

    while(src->peek(src, 0)->type == DBC_CTOK_LAND) {
        src->discard(src, 1);
        int64_t other = parseBitwiseOr(pre, src);
        result = result && other;
    }

    return result;
}

int64_t parseLogicalOr(DBCCPreprocessor* pre, DBCCTokenSource* src) {
    int64_t result = parseLogicalAnd(pre, src);

    while(src->peek(src, 0)->type == DBC_CTOK_LOR) {
        src->discard(src, 1);
        int64_t other = parseLogicalAnd(pre, src);
        result = result || other;
    }

    return result;
}

int64_t parseExpression(DBCCPreprocessor* pre, DBCCTokenSource* src) {
    return parseLogicalOr(pre, src);
}

bool dbc_cpreEvaluateCondition(DBCCPreprocessor* pre) {
    ErrorCode code = ERR_SUCCESS;

    DBC_SCRATCH_PUSH();
    DBCCTokenStream stream = dbc_ctokenStreamInit(dbc_scratchAllocator());
    stream.tokens = pre->condition;

    DBCCTokenSource* src = (DBCCTokenSource*)&stream;
    DBCCTokenStream output = dbc_ctokenStreamInit(dbc_scratchAllocator());

    bool expansionFlag = true;

    static const DBCCTokenType operators[] = {
        DBC_CTOK_LAND,
        DBC_CTOK_LOR,
        DBC_CTOK_LNOT,
        DBC_CTOK_PLUS,
        DBC_CTOK_MINUS,
        DBC_CTOK_MOD,
        DBC_CTOK_DIV,
        DBC_CTOK_BOR,
        DBC_CTOK_AMPERSAND,
        DBC_CTOK_BXOR,
        DBC_CTOK_BNOT,
        DBC_CTOK_EQUAL,
        DBC_CTOK_NEQUAL,
        DBC_CTOK_LEQUAL,
        DBC_CTOK_GEQUAL,
        DBC_CTOK_LESS,
        DBC_CTOK_GREATER,
        DBC_CTOK_LSHIFT,
        DBC_CTOK_RSHIFT,
        DBC_CTOK_LPAREN,
        DBC_CTOK_RPAREN
    };

    // 0 = Append, expanding macros
    // 1 = Append, ( | identifier -> 2, 0
    // 2 = Append, ident only -> 3
    // 3 = Append, ) only -> 0
    uint32_t state = 0;

    DBCCToken* tok;
    while (true) {
        tok = src->peek(src, 0);

        switch(state) {
            case 0: {
                if (tok->type == DBC_CTOK_INVALID) {
                    goto loopexit;
                }
                else if (tok->type == DBC_CTOK_DECNUMBER) {
                    if ((code = src->advance(src, 1, &output.tokens))) {
                        code = dbc_cpreError(pre, code, "Failed to append decimal number");
                        goto fail;
                    }
                }
                else if (tok->type == DBC_CTOK_IDENTIFIER) {
                    if (dbc_strequal(tok->content, "defined")) {
                        if ((code = src->advance(src, 1, &output.tokens))) {
                            code = dbc_cpreError(pre, code, "Failed to append defined identifier");
                            goto fail;
                        }

                        state = 1;
                    }
                    else {
                        DBCCPreproExpansionContext expansionContext = {
                            .pre = pre,
                            .input = src,
                            .output = &output.tokens,
                            .evalAsCondition = true,
                        };

                        if ((code = dbc_cpreExpand(&expansionContext))) {
                            code = dbc_cpreError(pre, code, "Failed to expand token: {str*}", tok->content);
                            goto fail;
                        }
                    }
                }
                else {
                    bool matches = false;
                    dbc_matches(tok->type, operators, matches);

                    if (!matches) {
                        code = dbc_cpreError(pre, ERR_PARSE_FAIL, "Illegal token type in conditional expression: {str*}", tok->content);
                        goto fail;
                    }

                    if ((code = src->advance(src, 1, &output.tokens))) {
                        code = dbc_cpreError(pre, code, "Failed to append operator token");
                        goto fail;
                    }
                }

                break;
            }
            case 1: {
                if (tok->type == DBC_CTOK_IDENTIFIER) {
                    if ((code = src->advance(src, 1, &output.tokens))) {
                        code = dbc_cpreError(pre, code, "Failed to append token");
                        goto fail;
                    }

                    state = 0;
                }
                else if (tok->type == DBC_CTOK_LPAREN) {
                    if ((code = src->advance(src, 1, &output.tokens))) {
                        code = dbc_cpreError(pre, code, "Failed to append token");
                        goto fail;
                    }

                    state = 2;
                }
                else if (!dbc_ctokenIsWhitespace(tok)) {
                    code = dbc_cpreError(pre, ERR_PARSE_FAIL, "defined expression may only be followed by ( or identifier");
                    goto fail;
                }
                else {
                    src->discard(src, 1);
                }
                break;
            }
            case 2: {
                if (tok->type != DBC_CTOK_IDENTIFIER) {
                    code = dbc_cpreError(pre, ERR_PARSE_FAIL, "defined() expression may only contain identifier");
                    goto fail;
                }

                if ((code = src->advance(src, 1, &output.tokens))) {
                    code = dbc_cpreError(pre, code, "Failed to append token");
                    goto fail;
                }

                state = 3;
                break;
            }
            case 3: {
                if (tok->type != DBC_CTOK_RPAREN) {
                    code = dbc_cpreError(pre, ERR_PARSE_FAIL, "defined() expression does not have closing parentheses");
                    goto fail;
                }

                if ((code = src->advance(src, 1, &output.tokens))) {
                    code = dbc_cpreError(pre, code, "Failed to append token");
                    goto fail;
                }

                state = 0;
                break;
            }
        }
    }
    loopexit:

    dbc_ctokensRemoveWhitespace(&output.tokens);

    int64_t numeric = parseExpression(pre, (DBCCTokenSource*)&output);
    bool result = numeric != 0;
    code = pre->code;
fail:
    DBC_SCRATCH_POP();
    return code ? false : result;
}

static ErrorCode dbc_cpreProcess(DBCCPreprocessor* pre) {
    ErrorCode code = ERR_SUCCESS;
    DBCCToken* tok = pre->input->peek(pre->input, 0);

    if (pre->loops++ > 100000) {
        return dbc_cpreError(pre, ERR_LOGIC_TRAP, "Emergency halt, >100000 loops in state: {char*}", dbc_cpreStateName(pre->states[0]));
    }

    if (dbc_strequal(tok->content, "MACRO_WITH_PARAM") && pre->states[0] == DBC_CPRE_CONDITION) { //TODO remove!
        dbc_print("here!");
    }

    switch(pre->states[0]) {
        case DBC_CPRE_HALT: return ERR_SUCCESS;
        case DBC_CPRE_SKIPWS: {
            if (dbc_ctokenIsNLBWS(tok)) { pre->input->discard(pre->input, 1); }
            else { dbc_cpreTransition(pre); }
            break;
        }
        case DBC_CPRE_DROP: {
            pre->input->discard(pre->input, 1);

            if (tok->type == DBC_CTOK_HASH) {
                dbc_cpreQueueState(pre, DBC_CPRE_SKIPWS);
                dbc_cpreQueueState(pre, DBC_CPRE_DIRECTIVE);
                dbc_cpreTransition(pre);
            }
            break;
        }
        case DBC_CPRE_BEGIN: {
            if (tok->type == DBC_CTOK_HASH) {
                pre->input->discard(pre->input, 1);
                dbc_cpreQueueState(pre, DBC_CPRE_SKIPWS);
                dbc_cpreQueueState(pre, DBC_CPRE_DIRECTIVE);
                dbc_cpreTransition(pre);
            }
            else if (tok->type == DBC_CTOK_DOCCOMMENT && !pre->config.keepDocComments) {
                pre->input->discard(pre->input, 1);
            }
            else if (dbc_ctokenIsComment(tok) && tok->type != DBC_CTOK_DOCCOMMENT && !pre->config.keepComments) {
                pre->input->discard(pre->input, 1);
            }
            else if (tok->type == DBC_CTOK_INVALID) {
                dbc_cpreTransition(pre); // Will eventually process all the states to halt
            }
            else if (tok->type == DBC_CTOK_IDENTIFIER && dbc_cmacroArrContains(&pre->macros, tok)) {
                DBCCPreproExpansionContext expansionContext = {
                    .pre = pre,
                    .input = pre->input,
                    .output = &pre->output
                };

                dbc_cpreExpand(&expansionContext);
            }
            else if (dbc_cpreBranchState(pre)) {
                if ((code = pre->input->advance(pre->input, 1, &pre->output))) {
                    return dbc_cpreError(pre, code, "Failed to advance token in state {char*}", dbc_cpreStateName(pre->states[0]));
                }
            }
            else {
                pre->input->discard(pre->input, 1);
            }
            break;
        }
        case DBC_CPRE_DIRECTIVE: {
            if (tok->type != DBC_CTOK_IDENTIFIER) {
                return dbc_cpreError(pre, ERR_PARSE_FAIL, "# must be followed by an identifier");
            }

            if (dbc_strequal(tok->content, "include")) {
                pre->input->discard(pre->input, 1);

                if (dbc_cpreBranchState(pre)) {
                    dbc_cpreQueueState(pre, DBC_CPRE_SKIPWS);
                    dbc_cpreQueueState(pre, DBC_CPRE_INCPATH);
                }
                else {
                    dbc_cpreQueueState(pre, DBC_CPRE_DROP);
                }

                dbc_cpreTransition(pre);
            }
            else if (dbc_strequal(tok->content, "define")) {
                pre->input->discard(pre->input, 1);

                if (dbc_cpreBranchState(pre)) {
                    dbc_cpreQueueState(pre, DBC_CPRE_SKIPWS);
                    dbc_cpreQueueState(pre, DBC_CPRE_MACRODEF_IDENTIFIER);
                }
                else {
                    dbc_cpreQueueState(pre, DBC_CPRE_DROP);
                }

                dbc_cpreTransition(pre);
            }
            else if (dbc_strequal(tok->content, "undef")) {
                pre->input->discard(pre->input, 1);

                if (dbc_cpreBranchState(pre)) {
                    dbc_cpreQueueState(pre, DBC_CPRE_SKIPWS);
                    dbc_cpreQueueState(pre, DBC_CPRE_UNDEF_IDENTIFIER);
                }
                else {
                    dbc_cpreQueueState(pre, DBC_CPRE_DROP);
                }

                dbc_cpreTransition(pre);
            }
            else if (dbc_strequal(tok->content, "if")) {
                pre->branchDepth++;
                pre->input->discard(pre->input, 1);

                if (dbc_cpreBranchState(pre)) {
                    dbc_cpreQueueState(pre, DBC_CPRE_SKIPWS);
                    dbc_cpreQueueState(pre, DBC_CPRE_CONDITION);
                }
                else {
                    dbc_cpreQueueState(pre, DBC_CPRE_DROP);
                }

                dbc_cpreTransition(pre);
            }
            else if (dbc_strequal(tok->content, "else")) {
                if (pre->branchCount == 0) {
                    return dbc_cpreError(pre, ERR_PARSE_FAIL, "#else outside of #if");
                }

                pre->input->discard(pre->input, 1);

                if (dbc_cpreBranchState(pre)) {
                    DBCCPreproBranchState* state = &pre->branches[pre->branchCount - 1];

                    if (state->any) {
                        state->active = false;
                    }
                    else {
                        state->active = true;
                        state->any = true;
                    }

                    dbc_cpreQueueState(pre, DBC_CPRE_EATLINE);
                    dbc_cpreQueueState(pre, DBC_CPRE_BEGIN);
                }
                else {
                    dbc_cpreQueueState(pre, DBC_CPRE_DROP);
                }

                dbc_cpreTransition(pre);
            }
            else if (dbc_strequal(tok->content, "elif")) {
                pre->input->discard(pre->input, 1);

                if (!dbc_cpreBranchAny(pre)) {
                    dbc_cpreQueueState(pre, DBC_CPRE_SKIPWS);
                    dbc_cpreQueueState(pre, DBC_CPRE_ELIF_CONDITION);
                }
                else {
                    dbc_cpreQueueState(pre, DBC_CPRE_DROP);
                }

                dbc_cpreTransition(pre);
            }
            else if (dbc_strequal(tok->content, "endif")) {
                pre->input->discard(pre->input, 1);

                if (pre->branchDepth == pre->branchCount) { // Only pop if the endif matches the branch we're processing
                    dbc_cpreBranchPop(pre);
                }

                pre->branchDepth--;             // Decrease the depth always, so we handle inactive branches
                dbc_cpreQueueState(pre, DBC_CPRE_EATLINE);
                dbc_cpreQueueState(pre, DBC_CPRE_BEGIN);
                dbc_cpreTransition(pre);
            }
            else if (dbc_strequal(tok->content, "ifdef")) {
                pre->branchDepth++;
                pre->input->discard(pre->input, 1);

                if (dbc_cpreBranchState(pre)) {
                    dbc_cpreQueueState(pre, DBC_CPRE_SKIPWS);
                    dbc_cpreQueueState(pre, DBC_CPRE_DEF_CONDITION);
                }
                else {
                    dbc_cpreQueueState(pre, DBC_CPRE_DROP);
                }

                dbc_cpreTransition(pre);
            }
            else if (dbc_strequal(tok->content, "ifndef")) {
                pre->branchDepth++;
                pre->input->discard(pre->input, 1);

                if (dbc_cpreBranchState(pre)) {
                    dbc_cpreQueueState(pre, DBC_CPRE_SKIPWS);
                    dbc_cpreQueueState(pre, DBC_CPRE_NDEF_CONDITION);
                }
                else {
                    dbc_cpreQueueState(pre, DBC_CPRE_DROP);
                }

                dbc_cpreTransition(pre);
            }
            else if (dbc_strequal(tok->content, "elifdef")) {
                pre->input->discard(pre->input, 1);

                if (dbc_cpreBranchState(pre)) {
                    dbc_cpreQueueState(pre, DBC_CPRE_SKIPWS);
                    dbc_cpreQueueState(pre, DBC_CPRE_DEF_ELIF_CONDITION);
                }
                else {
                    dbc_cpreQueueState(pre, DBC_CPRE_DROP);
                }

                dbc_cpreTransition(pre);
            }
            else if (dbc_strequal(tok->content, "elifndef")) {
                pre->input->discard(pre->input, 1);

                if (dbc_cpreBranchState(pre)) {
                    dbc_cpreQueueState(pre, DBC_CPRE_SKIPWS);
                    dbc_cpreQueueState(pre, DBC_CPRE_NDEF_ELIF_CONDITION);
                }
                else {
                    dbc_cpreQueueState(pre, DBC_CPRE_DROP);
                }

                dbc_cpreTransition(pre);
            }
            else if (dbc_strequal(tok->content, "error")) {
                pre->input->discard(pre->input, 1);

                if (dbc_cpreBranchState(pre)) {
                    dbc_cpreQueueState(pre, DBC_CPRE_SKIPWS);
                    dbc_cpreQueueState(pre, DBC_CPRE_ERRMSG);
                }
                else {
                    dbc_cpreQueueState(pre, DBC_CPRE_DROP);
                }

                dbc_cpreTransition(pre);
            }
            else if (dbc_strequal(tok->content, "warning")) {
                pre->input->discard(pre->input, 1);

                if (dbc_cpreBranchState(pre)) {
                    dbc_cpreQueueState(pre, DBC_CPRE_SKIPWS);
                    dbc_cpreQueueState(pre, DBC_CPRE_WARNMSG);
                }
                else {
                    dbc_cpreQueueState(pre, DBC_CPRE_DROP);
                }

                dbc_cpreTransition(pre);
            }
            else {
                return dbc_cpreError(pre, ERR_PARSE_FAIL, "Unknown directive: {str*}", tok->content);
            }
            break;
        }
        case DBC_CPRE_INCPATH: {
            if (tok->type != DBC_CTOK_INCLUDEPATH) {
                return dbc_cpreError(pre, ERR_PARSE_FAIL, "Include directive must be followed by an include path");
            }

            if (pre->config.includesAsComments) {
                DBC_SCRATCH_PUSH();

                strbuf buf = dbc_strbufInit(dbc_scratchAllocator());
                if ((pre->code = dbc_strbufAppend(&buf, "// #include "))) { DBC_SCRATCH_POP(); break; }
                if ((pre->code = dbc_strbufAppend(&buf, tok->content))) { DBC_SCRATCH_POP(); break; }

                DBCCTokenInfo tokInfo = {
                    .type = DBC_CTOK_LINECOMMENT,
                    .content = dbc_strviewFrom(&buf),
                    .line = tok->line,
                    .col = tok->col,
                };

                DBCCToken* commentToken = dbc_ctokenCreate(pre->compiler->outputAllocator, &tokInfo);
                if (!commentToken) { DBC_SCRATCH_POP(); pre->code = ERR_ALLOC_FAIL; }

                pre->code = dbc_ctokensAppend(&pre->output, commentToken);

                DBC_SCRATCH_POP();

                pre->input->discard(pre->input, 1);
                dbc_cpreTransitionNow(pre, DBC_CPRE_BEGIN);
            }
            else {
                DBC_SCRATCH_PUSH();

                strbuf pathBuf = dbc_strbufInit(dbc_scratchAllocator());
                strview incpath = dbc_strviewFrom(tok->content);

                if (dbc_strprefix(incpath, "<") || dbc_strprefix(incpath, "\"")) { dbc_strviewAdvanceBy(&incpath, 1); }
                if (dbc_strsuffix(incpath, ">")|| dbc_strsuffix(incpath, "\"")) { dbc_strviewAdvanceBy(&incpath, 1); }

                for(size_t i = 0; i < pre->compiler->includeCount; i++) {
                    dbc_strbufClear(&pathBuf);
                    dbc_strbufAppend(&pathBuf, pre->compiler->includePaths[i]);
                    if (dbc_strlen(&pathBuf) && !dbc_strsuffix(&pathBuf, "/")) { dbc_strbufAppend(&pathBuf, "/"); }
                    dbc_strbufAppend(&pathBuf, incpath);

                    if (dbc_fileExists(dbc_strviewFrom(&pathBuf))) {
                        break;
                    }
                }

                if (dbc_fileExists(dbc_strviewFrom(&pathBuf))) {
                    pre->input->discard(pre->input, 1);

                    DBCOptCTokenArray olex = dbc_ccompilerLexFile(pre->compiler, dbc_strviewFrom(&pathBuf));
                    if (!olex.valid) {
                        code = dbc_cpreError(pre, olex.code, "Failed to lex file");
                    }
                    else {
                        pre->input->interleave(pre->input, &olex.value);
                        dbc_ctokensDeinit(&olex.value);
                    }

                    dbc_cpreTransitionNow(pre, DBC_CPRE_BEGIN);
                }
                else {
                    code = dbc_cpreError(pre, ERR_FILE_NOT_FOUND, "Failed to find include path: {str*}", tok->content);
                }

                DBC_SCRATCH_POP();
            }

            break;
        }
        case DBC_CPRE_MACRODEF_IDENTIFIER: {
            if (tok->type != DBC_CTOK_IDENTIFIER) {
                return dbc_cpreError(pre, ERR_PARSE_FAIL, "Macros must be identifiers");
            }

            pre->macroIdentifier = tok;
            pre->input->discard(pre->input, 1);

            DBCCToken* next = pre->input->peek(pre->input, 0);
            if (next->type == DBC_CTOK_LPAREN) {
                pre->isParametricMacro = true;
                dbc_cpreTransitionNow(pre, DBC_CPRE_MACRODEF_ARGS);
            }
            else {
                dbc_cpreQueueState(pre, DBC_CPRE_SKIPWS);
                dbc_cpreQueueState(pre, DBC_CPRE_DEFBODY);
                dbc_cpreTransition(pre);
            }
            break;
        }
        case DBC_CPRE_MACRODEF_ARGS: {
            if (tok->type == DBC_CTOK_LPAREN) {
                pre->input->discard(pre->input, 1);

                if (++pre->parenDepth > 1) {
                    return dbc_cpreError(pre, ERR_PARSE_FAIL, "Multiple layers of parentheses not allowed in macro arguments");
                }
            }
            else if (tok->type == DBC_CTOK_RPAREN) {
                pre->input->discard(pre->input, 1);

                if (--pre->parenDepth == 0) {
                    if (pre->curMacroArg) {
                        if ((code = dbc_ctokensAppend(&pre->macroArgs, pre->curMacroArg))) {
                            return dbc_cpreError(pre, code, "Failed to append token to macro definition arguments array");
                        }
                        pre->curMacroArg = NULL;
                    }

                    dbc_cpreQueueState(pre, DBC_CPRE_SKIPWS);
                    dbc_cpreQueueState(pre, DBC_CPRE_DEFBODY);
                    dbc_cpreTransition(pre);
                }
            }
            else if (tok->type == DBC_CTOK_COMMA) {
                if (!pre->curMacroArg) {
                    return dbc_cpreError(pre, ERR_PARSE_FAIL, "Comma with no identifier. Macro missing argument?");
                }

                pre->code = dbc_ctokensAppend(&pre->macroArgs, pre->curMacroArg);
                pre->curMacroArg = NULL;
                pre->input->discard(pre->input, 1);
            }
            else if (tok->type == DBC_CTOK_IDENTIFIER || tok->type == DBC_CTOK_VARARG) {
                if (pre->curMacroArg) {
                    return dbc_cpreError(pre, ERR_PARSE_FAIL, "Macro arguments not separated by comma");
                }

                pre->curMacroArg = tok;
                pre->input->discard(pre->input, 1);
            }
            else if (dbc_ctokenIsNLBWS(tok)) {
                pre->input->discard(pre->input, 1);
            }
            else {
                return dbc_cpreError(pre, ERR_PARSE_FAIL, "Illegal token type in macro arguments: {char*} {str*}", dbc_ctokenTypeName(tok->type), tok->content);
            }

            break;
        }
        case DBC_CPRE_DEFBODY: {
            if (tok->type == DBC_CTOK_NEWLINE || tok->type == DBC_CTOK_INVALID) {
                DBC_ASSERT(pre->macroIdentifier, "Illegal state achieved, ending macro with no identifier");

                DBCCMacro macro = {
                    .identifier = pre->macroIdentifier,
                    .body = pre->macroBody,
                    .arguments = pre->macroArgs,
                    .isParametric = pre->isParametricMacro
                };

                if (dbc_ctokensAt(&pre->macroArgs, pre->macroArgs.count - 1)->type == DBC_CTOK_VARARG) {
                    macro.vararg = true;
                    dbc_ctokensPop(&macro.arguments);
                }

                pre->code = dbc_cmacroArrAppend(&pre->macros, &macro);
                pre->macroIdentifier = NULL;
                pre->macroBody = dbc_ctokensInit(pre->a);
                pre->macroArgs = dbc_ctokensInit(pre->a);
                pre->isParametricMacro = false;

                dbc_cpreQueueState(pre, DBC_CPRE_EATLINE);
                dbc_cpreQueueState(pre, DBC_CPRE_BEGIN);
                dbc_cpreTransition(pre);
            }
            else {
                if ((code = dbc_ctokensAppend(&pre->macroBody, tok))) {
                    return dbc_cpreError(pre, code, "Failed to append macro body token: {code}", pre->code);
                }

                pre->input->discard(pre->input, 1);
            }
            break;
        }
        case DBC_CPRE_UNDEF_IDENTIFIER: {
            if (tok->type != DBC_CTOK_IDENTIFIER) {
                return dbc_cpreError(pre, ERR_PARSE_FAIL, "Undef must be followed by an identifier");
            }
            dbc_cmacroArrErase(&pre->macros, tok->content->data);
            pre->input->discard(pre->input, 1);

            dbc_cpreQueueState(pre, DBC_CPRE_EATLINE);
            dbc_cpreQueueState(pre, DBC_CPRE_BEGIN);
            dbc_cpreTransition(pre);
            break;
        }
        case DBC_CPRE_CONDITION: {

            if (tok->type == DBC_CTOK_NEWLINE) {
                if (pre->condition.count == 0) {
                    return dbc_cpreError(pre, ERR_PARSE_FAIL, "#if must be followed by an evaluable expression");
                }

                bool cond = dbc_cpreEvaluateCondition(pre);
                dbc_ctokensClear(&pre->condition);

                if ((code = dbc_cpreBranchPush(pre, cond))) {
                    return dbc_cpreError(pre, code, "Failed to push branch state");
                }

                dbc_cpreQueueState(pre, DBC_CPRE_EATLINE);

                pre->input->discard(pre->input, 1);
                if (cond) {
                    dbc_cpreQueueState(pre, DBC_CPRE_BEGIN);
                }
                else {
                    dbc_cpreQueueState(pre, DBC_CPRE_DROP);
                }

                dbc_cpreTransition(pre);
            }
            else {
                pre->input->discard(pre->input, 1);
                if (!dbc_ctokenIsNLBWS(tok)) {
                    dbc_ctokensAppend(&pre->condition, tok);
                }
            }
            break;
        }
        case DBC_CPRE_EATLINE: {
            if (!dbc_ctokenIsWhitespace(tok)) {
                dbc_cpreTransition(pre);
            }
            else {
                pre->input->discard(pre->input, 1);

                if (tok->type == DBC_CTOK_NEWLINE) {
                    dbc_cpreTransition(pre);
                }
            }
            break;
        }
        case DBC_CPRE_ELIF_CONDITION: {
            if (tok->type == DBC_CTOK_NEWLINE) {
                if (pre->condition.count == 0) {
                    return dbc_cpreError(pre, ERR_PARSE_FAIL, "#elif must be followed by an evaluable expression");
                }

                bool cond = dbc_cpreEvaluateCondition(pre);
                dbc_ctokensClear(&pre->condition);

                // Safe to do like this, because we won't ever enter
                // this state if we're inactive
                DBCCPreproBranchState* state = &pre->branches[pre->branchCount - 1];
                state->active = state->any = cond;

                dbc_cpreQueueState(pre, DBC_CPRE_EATLINE);

                pre->input->discard(pre->input, 1);
                if (cond) {
                    dbc_cpreQueueState(pre, DBC_CPRE_BEGIN);
                }
                else {
                    dbc_cpreQueueState(pre, DBC_CPRE_DROP);
                }

                dbc_cpreTransition(pre);
            }
            else {
                pre->input->discard(pre->input, 1);
                if (!dbc_ctokenIsNLBWS(tok)) {
                    dbc_ctokensAppend(&pre->condition, tok);
                }
            }
            break;
        }
        case DBC_CPRE_DEF_CONDITION: {
            if (tok->type != DBC_CTOK_IDENTIFIER) {
                return dbc_cpreError(pre, ERR_PARSE_FAIL, "#ifdef must be followed by an identifier");
            }

            bool cond = false;
            for(size_t i = 0; i < pre->macros.count; i++) {
                if (dbc_strequal(tok->content, pre->macros.macros[i].identifier->content)) {
                    cond = true;
                    break;
                }
            }

            if ((code = dbc_cpreBranchPush(pre, cond))) {
                return dbc_cpreError(pre, code, "Failed to push branch state");
            }

            dbc_cpreQueueState(pre, DBC_CPRE_EATLINE);

            pre->input->discard(pre->input, 1);
            if (cond) {
                dbc_cpreQueueState(pre, DBC_CPRE_BEGIN);
            }
            else {
                dbc_cpreQueueState(pre, DBC_CPRE_DROP);
            }

            dbc_cpreTransition(pre);
            break;
        }
        case DBC_CPRE_NDEF_CONDITION: {
            if (tok->type != DBC_CTOK_IDENTIFIER) {
                return dbc_cpreError(pre, ERR_PARSE_FAIL, "#ifndef must be followed by an identifier");
            }

            bool cond = true;
            for(size_t i = 0; i < pre->macros.count; i++) {
                if (dbc_strequal(tok->content, pre->macros.macros[i].identifier->content)) {
                    cond = false;
                    break;
                }
            }

            if ((code = dbc_cpreBranchPush(pre, cond))) {
                return dbc_cpreError(pre, code, "Failed to push branch state");
            }

            dbc_cpreQueueState(pre, DBC_CPRE_EATLINE);

            pre->input->discard(pre->input, 1);
            if (cond) {
                dbc_cpreQueueState(pre, DBC_CPRE_BEGIN);
            }
            else {
                dbc_cpreQueueState(pre, DBC_CPRE_DROP);
            }

            dbc_cpreTransition(pre);
            break;
        }
        case DBC_CPRE_ERRMSG: {
            return dbc_cpreError(pre, ERR_COMPILATION_FAILED, "#error: {str*}", tok->content);
        }
        case DBC_CPRE_WARNMSG: {
            DBC_WARN("#warning: {str*}", tok->content);
            pre->input->discard(pre->input, 1);
            dbc_cpreTransitionNow(pre, DBC_CPRE_EATLINE);
            break;
        }
        default:
            return dbc_cpreError(pre, ERR_UNHANDLED_CASE, "Unhandled state: {char*}", dbc_cpreStateName(pre->states[0]));
    }

    return code;
}

DBCOptCTokenArray dbc_cpreproTokens(DBCCPreprocessor* preprocessor, const DBCCTokenArray* tokens) {
    dbc_cpreproReset(preprocessor);

    ErrorCode code;
    if ((code = preprocessor->input->extend(preprocessor->input, tokens))) {
        return (DBCOptCTokenArray){ .code = code };
    }

    while(preprocessor->states[0] != DBC_CPRE_HALT && !preprocessor->code) {
        dbc_cpreProcess(preprocessor);
    }

    // Always clear the weft on exit. If we exited in an error state, it may remain charged
    dbc_ctokWeftClear(&preprocessor->weft);

    if (preprocessor->code && !preprocessor->compiler->partialOutput) {
        dbc_ctokensDeinit(&preprocessor->output);
    }

    return (DBCOptCTokenArray){
        .valid = preprocessor->code == ERR_SUCCESS,
        .code = preprocessor->code,
        .error = preprocessor->err,
        .value = preprocessor->output
    };
}


void dbc_cpreproDeinit(DBCCPreprocessor* preprocessor) {
    dbc_cpreproReset(preprocessor);

    dbc_ctokWeftDeinit(&preprocessor->weft);
    dbc_ctokensDeinit(&preprocessor->macroArgs);
    dbc_ctokensDeinit(&preprocessor->macroBody);
    dbc_ctokensDeinit(&preprocessor->condition);
    dbc_cmacroArrDeinit(&preprocessor->macros);

    memset(preprocessor, 0, sizeof(*preprocessor));
}

void dbc_cpreproReset(DBCCPreprocessor* preprocessor) {
    dbc_cpreAllStates(preprocessor, DBC_CPRE_HALT);
    dbc_cpreQueueState(preprocessor, DBC_CPRE_BEGIN);

    preprocessor->code = ERR_SUCCESS;
    preprocessor->macroIdentifier = NULL;
    preprocessor->parenDepth = 0;
    preprocessor->loops = 0;
    preprocessor->err = (DBCCError){0};
    preprocessor->output = dbc_ctokensInit(preprocessor->a);

    dbc_cmacroArrClear(&preprocessor->macros);
    preprocessor->macros = dbc_cmacroArrInit(preprocessor->a);

    if (preprocessor->macroArgs.a) {
        dbc_ctokensClear(&preprocessor->macroArgs);
    }
    else {
        preprocessor->macroArgs = dbc_ctokensInit(preprocessor->a);
    }

    if (preprocessor->macroBody.a) {
        dbc_ctokensClear(&preprocessor->macroBody);
    }
    else {
        preprocessor->macroBody = dbc_ctokensInit(preprocessor->a);
    }

    if (preprocessor->condition.a) {
        dbc_ctokensClear(&preprocessor->condition);
    }
    else {
        preprocessor->condition = dbc_ctokensInit(preprocessor->a);
    }

    preprocessor->macroIdentifier = NULL;
    preprocessor->curMacroArg = NULL;

    dbc_ctokWeftClear(&preprocessor->weft);
}

ErrorCode dbc_cpreproInit(DBCCPreprocessor* preprocessor, DBCCCompiler* compiler, DBCCContext* nullable ctx) {
    preprocessor->a = ctx && ctx->alloc ? ctx->alloc : dbc_globalAllocator();
    preprocessor->compiler = compiler;
    preprocessor->lexer = &compiler->lexer;
    preprocessor->config.keepComments = ctx ? ctx->preprocessor.keepComments : false;
    preprocessor->config.includesAsComments = ctx ? ctx->preprocessor.includesAsComments : false;
    preprocessor->config.keepDocComments = ctx ? ctx->preprocessor.keepDocComments : false;

    if (preprocessor->config.keepComments) {
        preprocessor->config.keepDocComments = true;
    }

    preprocessor->config.maxStackDepth = ctx && ctx->preprocessor.maxStackDepth != 0 ? ctx->preprocessor.maxStackDepth : 256;
    preprocessor->weft = dbc_ctokWeftInit(preprocessor->a);
    preprocessor->input = (DBCCTokenSource*)&preprocessor->weft;
    preprocessor->expansion = dbc_cmacroExpArrInit(preprocessor->a);

    return ERR_SUCCESS;
}

void dbc_cprePrintDefineTable(DBCCPreprocessor* preprocessor) {
    for(size_t i = 0; i < preprocessor->macros.count; i++) {
        DBCCMacro* macro = &preprocessor->macros.macros[i];

        if (macro->arguments.count == 0) {
            dbc_print("#define {str*} !\\n", macro->identifier->content);
            for(size_t j = 0; j < macro->body.count; j++) {
                dbc_print("{str*}!\\n", macro->body.tokens[j]->content);
            }
            dbc_print("");
        }
        else {
            dbc_print("#define {str*}(!\\n", macro->identifier->content);

            for(size_t j = 0; j < macro->arguments.count; j++) {
                dbc_print("{str*}!\\n", macro->arguments.tokens[j]->content);

                if (j != macro->arguments.count - 1) {
                    dbc_print(", !\\n");
                }
            }

            dbc_print(") !\\n");

            for(size_t j = 0; j < macro->body.count; j++) {
                dbc_print("{str*}!\\n", macro->body.tokens[j]->content);
            }

            dbc_print("");
        }
    }
}

void dbc_cprePrintCodePeek(DBCCPreprocessor* pre, DBCCTokenSource* input, uint32_t range, const char* nullable additionalMsg) {
    ErrorCode code;
    DBC_SCRATCH_PUSH();

    DBCCTokenStream stream = dbc_ctokenStreamInit(dbc_scratchAllocator());
    DBCCTokenSource* src = (DBCCTokenSource*)&stream;
    ssize_t center;

    try(input->zone(input, range, &stream, &center)) {
        dbc_print("Failed to get token zone: {code}", code);
        return;
    }

    DBCCToken* goldenBoy = NULL;
    for(ssize_t i = 0; i < stream.tokens.count; i++) {
        DBCCToken* tok = src->peek(src, i);
        dbc_print("{str*}!\\n", tok->content);

        if (i == center) {
            goldenBoy = tok;
            if (additionalMsg) { dbc_print(" <-- [{char*}]!\\n", additionalMsg); }
        }
    }

    dbc_print("\n");
    dbc_print("{strview}:{size_t}:{size_t}", __dbc_ccompilerPathFor(pre->compiler, goldenBoy->fileid), goldenBoy->line, goldenBoy->col);
    DBC_SCRATCH_POP();
}
