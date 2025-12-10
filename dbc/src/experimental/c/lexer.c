#define DBC_INTERNAL
#include "dbc/experimental/c/lexer.h"
#include "dbc/experimental/c/compiler.h"
#include "dbc/experimental/c/token.h"
#include "dbc/core/log.h"

// Note that:
// 1) These are ordered such that no token is a prefix of any following tokens
// 2) The two array orders match perfectly
static const char* oneshots[] = {
    " ", "\t", "\n",
    "(", ")",
    "{", "}",
    "[", "]",
    "*=",
    ":", ";", "?", "*", "#", ",",
    "&&", "&",
    "...", ".",
    "->", "--", "-=", "-",
    "++", "+=", "+",
    "~=", "~",
    "||", "|=", "|",
    "^=", "^",
    "/=", "/",
    "%=", "%",
    "<<=", "<<", "<=", "<",
    ">>=", ">>", ">=", ">",
    "==", "=", "!=", "!",
    "\\\n"
};

static const DBCCTokenType onetypes[] = {
    DBC_CTOK_SPACE, DBC_CTOK_TAB, DBC_CTOK_NEWLINE,
    DBC_CTOK_LPAREN, DBC_CTOK_RPAREN,
    DBC_CTOK_LCURLY, DBC_CTOK_RCURLY,
    DBC_CTOK_LSQUARE, DBC_CTOK_RSQUARE,
    DBC_CTOK_MULASSIGN,
    DBC_CTOK_COLON, DBC_CTOK_SEMICOLON, DBC_CTOK_QUESTION, DBC_CTOK_ASTERISK, DBC_CTOK_HASH, DBC_CTOK_COMMA,
    DBC_CTOK_LAND, DBC_CTOK_AMPERSAND,
    DBC_CTOK_VARARG, DBC_CTOK_DOT,
    DBC_CTOK_ARROW, DBC_CTOK_DECREMENT, DBC_CTOK_MINUSASSIGN, DBC_CTOK_MINUS,
    DBC_CTOK_INCREMENT, DBC_CTOK_PLUSASSIGN, DBC_CTOK_PLUS,
    DBC_CTOK_BNOTASSIGN, DBC_CTOK_BNOT,
    DBC_CTOK_LOR, DBC_CTOK_BORASSIGN, DBC_CTOK_BOR,
    DBC_CTOK_BXORASSIGN, DBC_CTOK_BXOR,
    DBC_CTOK_DIVASSIGN, DBC_CTOK_DIV,
    DBC_CTOK_MODASSIGN, DBC_CTOK_MOD,
    DBC_CTOK_LSHIFTASSIGN, DBC_CTOK_LSHIFT, DBC_CTOK_LEQUAL, DBC_CTOK_LESS,
    DBC_CTOK_RSHIFTASSIGN, DBC_CTOK_RSHIFT, DBC_CTOK_GEQUAL, DBC_CTOK_GREATER,
    DBC_CTOK_EQUAL, DBC_CTOK_ASSIGN, DBC_CTOK_NEQUAL, DBC_CTOK_LNOT,
    DBC_CTOK_CONTINUEDLINE
};

static_assert(arraylen(oneshots) == arraylen(onetypes), "Token/Type arrays not equal length!");



const char* dbc_clexStateName(DBCCLexState state) {
    switch(state) {
        case DBC_CLEX_HALT: return "DBC_CLEX_HALT";
        case DBC_CLEX_BEGIN: return "DBC_CLEX_BEGIN";
        case DBC_CLEX_STRINGLIT: return "DBC_CLEX_STRINGLIT";
        case DBC_CLEX_CHARLIT: return "DBC_CLEX_CHARLIT";
        case DBC_CLEX_STRINGLIT_ESCAPE: return "DBC_CLEX_STRINGLIT_ESCAPE";
        case DBC_CLEX_CHARLIT_ESCAPE: return "DBC_CLEX_CHARLIT_ESCAPE";
        case DBC_CLEX_IDENTIFIER: return "DBC_CLEX_IDENTIFIER";
        case DBC_CLEX_DECNUM: return "DBC_CLEX_DECNUM";
        case DBC_CLEX_HEXNUM: return "DBC_CLEX_HEXNUM";
        case DBC_CLEX_BINNUM: return "DBC_CLEX_BINNUM";
        case DBC_CLEX_OCTNUM: return "DBC_CLEX_OCTNUM";
        case DBC_CLEX_INCLUDEPATH: return "DBC_CLEX_INCLUDEPATH";
        case DBC_CLEX_LINECOMMENT: return "DBC_CLEX_LINECOMMENT";
        case DBC_CLEX_BLOCKCOMMENT: return "DBC_CLEX_BLOCKCOMMENT";
        default: return "Unknown";
    }
}

ErrorCode dbc_csrcStreamInit(DBCCSourceStream* stream, DBCOptStream* input, size_t windowSize, DBCAllocator* a) {
    if (windowSize % 2 == 0) { windowSize++; }

    stream->a = a;
    stream->peekBuffer = dbc_strbufInit(a);
    stream->input = input;
    stream->pos = 0;
    stream->line = 1;
    stream->col = 1;

    // Charge the peek buffer
    ErrorCode code;
    if ((code = dbc_strbufReserve(&stream->peekBuffer, windowSize + 1))) { // +1 for null terminator
        return code;
    }

    for(size_t i = 0; i < (windowSize - 1) / 2; i++) {
        dbc_strbufAppendChar(&stream->peekBuffer, 0);
    }

    DBCOptNumber onum = dbc_strbufReadFromStream(&stream->peekBuffer, stream->input, ((windowSize - 1) / 2) + 1);
    if (!onum.valid) {
        dbc_strbufDeinit(&stream->peekBuffer);
        return onum.code;
    }

    return ERR_SUCCESS;
}

void dbc_csrcDeinit(DBCCSourceStream* stream) {
    dbc_strbufDeinit(&stream->peekBuffer);
}

char dbc_csrcPeek(DBCCSourceStream* src, ssize_t dist) {
    #define WINDOWLEN(src) ((src->peekBuffer.buflen - 1) / 2)

    DBC_ASSERT(dist >= -WINDOWLEN(src) || dist <= WINDOWLEN(src), "Peeked outside peek buffer range");
    ssize_t tgt = WINDOWLEN(src) + dist;
    return src->peekBuffer.data[tgt];
}

ErrorCode dbc_csrcDiscard(DBCCSourceStream* src, size_t count) {
    return dbc_csrcAdvance(src, count, NULL);
}

ErrorCode dbc_csrcAdvance(DBCCSourceStream* src, size_t count, strbuf* nullable out) {
    ErrorCode code;
    for(size_t i = 0; i < count; i++) {
        char c;

        DBCOptNumber onum = dbc_streamRead(src->input, &c, 1);
        if (!onum.valid) {
            if (onum.code == ERR_END_OF_STREAM) {
                c = '\0';
            }
            else {
                return onum.code;
            }
        }

        if (c == '\n') {
            src->line++;
            src->col = 1;
        }
        else {
            src->col++;
        }

        if (c != '\0') {
            src->pos++;
        }

        if (out) {
            char current = dbc_csrcPeek(src, 0);
            if ((code = dbc_strbufAppend(out, current))) { return code; }
        }

        if ((code = dbc_strbufRollChar(&src->peekBuffer, c))) { return code; }
    }

    return ERR_SUCCESS;
}


ErrorCode dbc_clexerInit(DBCCLexer* lexer, DBCCCompiler* compiler, DBCCContext* nullable ctx) {
    PARAM_CHECK(lexer, return ERR_ILLEGAL_PARAMS; );

    memset(lexer, 0, sizeof(*lexer));

    lexer->a = ctx && ctx->alloc ? ctx->alloc : dbc_globalAllocator();
    lexer->compiler = compiler;

    lexer->tokenBuffer = dbc_strbufInit(lexer->a);

    lexer->config.omitComments = ctx ? ctx->lexer.omitComments : false;
    lexer->config.omitWhitespace = ctx ? ctx->lexer.omitWhitespace : false;

    return ERR_SUCCESS;
}

void dbc_clexerDeinit(DBCCLexer* lexer) {
    dbc_strbufDeinit(&lexer->tokenBuffer);
    dbc_csrcDeinit(&lexer->input);
    memset(lexer, 0, sizeof(*lexer));
}

void dbc_clexerReset(DBCCLexer* lexer) {
    lexer->state = DBC_CLEX_BEGIN;
    dbc_strbufClear(&lexer->tokenBuffer);
    lexer->code = ERR_SUCCESS;
    lexer->tokenActive = false;
    lexer->loops = 0;
    lexer->metaState = 0;
    lexer->error = (DBCCError){0};
    lexer->output = dbc_ctokensInit(lexer->a);
}


static void dbc_clexPushBuffer(DBCCLexer* lexer, DBCCTokenType type) {
    DBCCTokenInfo tokinfo = {
        .content = dbc_strviewFrom(&lexer->tokenBuffer),
        .line = lexer->tokLine,
        .col = lexer->tokCol,
        .type = type,
        .fileid = lexer->compiler->pathStackCount == 0 ? 0 : lexer->compiler->pathStack[lexer->compiler->pathStackCount - 1],
        .flags = lexer->tokenFlags
    };

    lexer->tokenFlags = 0;

    static const DBCCTokenType whitespaces[] = {
        DBC_CTOK_SPACE, DBC_CTOK_TAB, DBC_CTOK_CONTINUEDLINE, DBC_CTOK_NEWLINE
    };

    static const DBCCTokenType comments[] = {
        DBC_CTOK_LINECOMMENT, DBC_CTOK_BLOCKCOMMENT
    };

    bool emitToken = true;

    if (lexer->config.omitWhitespace) {
        for(size_t i = 0; i < arraylen(whitespaces); i++) {
            if (tokinfo.type == whitespaces[i]) {
                emitToken = false;
                break;
            }
        }
    }

    if (lexer->config.omitComments) {
        for(size_t i = 0; i < arraylen(comments); i++) {
            if (tokinfo.type == comments[i]) {
                emitToken = false;
                break;
            }
        }
    }

    if (lexer->config.omitDocs && tokinfo.type == DBC_CTOK_DOCCOMMENT) {
        emitToken = false;
    }

    if (emitToken) {
        DBCCToken* tok = dbc_ctokenCreate(lexer->compiler->outputAllocator, &tokinfo);
        if (!tok) {
            lexer->code = ERR_ALLOC_FAIL;
        }

        dbc_ctokensAppend(&lexer->output, tok);
        DBC_VERBOSE("Completed token: ({char*}, {strview})", dbc_ctokenTypeName(tokinfo.type), tokinfo.content);
    }

    if (lexer->metaState == 0) {
        if (type == DBC_CTOK_HASH) {
            lexer->metaState = 1;
        }
    }
    else if (lexer->metaState == 1) {
        if (type == DBC_CTOK_IDENTIFIER) {
            if (dbc_strequal(&lexer->tokenBuffer, "include")) {
                lexer->metaState = 2;
            }
            else {
                lexer->metaState = 0;
            }
        }
        else if (type != DBC_CTOK_SPACE && type != DBC_CTOK_TAB) {
            lexer->metaState = 0;
        }
    }

}

static void dbc_clexStartToken(DBCCLexer* lexer) {
    dbc_strbufClear(&lexer->tokenBuffer);
    lexer->tokPos = lexer->input.pos;
    lexer->tokCol = lexer->input.col;
    lexer->tokLine = lexer->input.line;
    lexer->tokenActive = true;
}

static void dbc_clexEndToken(DBCCLexer* lexer, DBCCTokenType type) {
    dbc_clexPushBuffer(lexer, type);
    lexer->tokenActive = false;
}

static void dbc_clexOneshotToken(DBCCLexer* lexer, size_t len, DBCCTokenType type) {
    dbc_clexStartToken(lexer);
    if (lexer->code) { return; }
    lexer->code = dbc_csrcAdvance(&lexer->input, len, &lexer->tokenBuffer);
    if (lexer->code) { return; }
    dbc_clexEndToken(lexer, type);
}

static void dbc_clexTransition(DBCCLexer* lexer, DBCCLexState state) {
    lexer->state = state;
    lexer->loops = 0;
}

static void dbc_clexError(DBCCLexer* lexer, const char* msg, ...) {
    lexer->state = DBC_CLEX_HALT;
    lexer->code = ERR_INVALID_STATE;

    DBC_SCRATCH_PUSH();
    strbuf buf = dbc_strbufInit(dbc_scratchAllocator());

    va_list args;
    va_start(args, msg);
    dbc_vstrbufFormat(&buf, msg, &args);
    va_end(args);

    DBCCError* err = __dbc_ccompilerMakeError(lexer->compiler, DBC_CERR_LEX, dbc_strviewFrom(&buf));

    if (err) {
        err->col = lexer->input.col;
        err->line = lexer->input.line;
        err->pos = lexer->input.pos;
        err->file = __dbc_ccompilerCurrentPath(lexer->compiler);
    }

    DBC_SCRATCH_POP();
}

static bool dbc_clexSeqMatch(DBCCLexer* lexer, const char* seq, DBCCTokenType type) {
    ssize_t off = 0;
    bool all = true;

    while(*seq) {
        if (*seq != dbc_csrcPeek(&lexer->input, off)) {
            all = false;
            break;
        }

        seq++;
        off++;
    }

    if (all) {
        dbc_clexOneshotToken(lexer, off, type);
    }

    return all;
}

static void dbc_clexProcess(DBCCLexer* lexer) {
    char c = dbc_csrcPeek(&lexer->input, 0);
    if (c == '\0' || lexer->code) { lexer->state = DBC_CLEX_HALT; }

    if (lexer->loops++ > 100000) {
        dbc_clexError(lexer, "Emergency halt, >100000 loops, state machine error. State: {char*}", dbc_clexStateName(lexer->state));
    }

    DBC_VERBOSE("({char*}, '{char}', \"{strbuf*}\")", dbc_clexStateName(lexer->state), c, &lexer->tokenBuffer);

    switch (lexer->state) {
        case DBC_CLEX_HALT: return;
        case DBC_CLEX_BEGIN: {
            if (lexer->metaState == 2 && (c == '<' || c == '"')) {
                dbc_clexStartToken(lexer);
                dbc_clexTransition(lexer, DBC_CLEX_INCLUDEPATH);
                break;
            }

            if (c == '"') {
                dbc_csrcDiscard(&lexer->input, 1);
                dbc_clexStartToken(lexer);
                dbc_clexTransition(lexer, DBC_CLEX_STRINGLIT);
            }
            else if (c == '\'') {
                dbc_csrcDiscard(&lexer->input, 1);
                dbc_clexStartToken(lexer);
                dbc_clexTransition(lexer, DBC_CLEX_CHARLIT);
            }
            else if (c == '_' || dbc_isAlpha(c)) {
                dbc_clexStartToken(lexer);
                dbc_clexTransition(lexer, DBC_CLEX_IDENTIFIER);
            }
            else if (dbc_isNumber(c)) {
                if (c == 0) {
                    char next = dbc_csrcPeek(&lexer->input, 1);

                    if (next == 'b') {
                        dbc_csrcDiscard(&lexer->input, 2);
                        dbc_clexStartToken(lexer);
                        dbc_clexTransition(lexer, DBC_CLEX_BINNUM);
                    }
                    else if (next == 'x') {
                        dbc_csrcDiscard(&lexer->input, 2);
                        dbc_clexStartToken(lexer);
                        dbc_clexTransition(lexer, DBC_CLEX_HEXNUM);
                    }
                    else if (dbc_isNumber(next)) {
                        dbc_csrcDiscard(&lexer->input, 1);
                        dbc_clexStartToken(lexer);
                        dbc_clexTransition(lexer, DBC_CLEX_OCTNUM);
                    }
                    else {
                        dbc_clexStartToken(lexer);
                        dbc_clexTransition(lexer, DBC_CLEX_DECNUM);
                    }
                }
                else {
                    dbc_clexStartToken(lexer);
                    dbc_clexTransition(lexer, DBC_CLEX_DECNUM);
                }
            }
            else if (c == '/' && dbc_csrcPeek(&lexer->input, 1) == '/') {
                dbc_clexStartToken(lexer);
                dbc_clexTransition(lexer, DBC_CLEX_LINECOMMENT);
            }
            else if (c == '/' && dbc_csrcPeek(&lexer->input, 1) == '*') {
                dbc_clexStartToken(lexer);
                dbc_clexTransition(lexer, DBC_CLEX_BLOCKCOMMENT);
            }
            else {
                bool matched = false;
                for (size_t i = 0; i < arraylen(oneshots); i++) {
                    if (dbc_clexSeqMatch(lexer, oneshots[i], onetypes[i])) {
                        matched = true;
                        break;
                    }
                }

                if (!matched) {
                    dbc_clexError(lexer, "Unhandled input {char*}({char})", dbc_clexStateName(lexer->state), c);
                }
            }
            break;
        }
        case DBC_CLEX_STRINGLIT: {
            if (c == '\\') {
                dbc_csrcDiscard(&lexer->input, 1);
                dbc_clexTransition(lexer, DBC_CLEX_STRINGLIT_ESCAPE);
            }
            else if (c == '"') {
                dbc_clexEndToken(lexer, DBC_CTOK_STRINGLIT);
                dbc_csrcDiscard(&lexer->input, 1);
                dbc_clexTransition(lexer, DBC_CLEX_BEGIN);
            }
            else {
                dbc_csrcAdvance(&lexer->input, 1, lexer->tokenActive ? &lexer->tokenBuffer : NULL);
            }
            break;
        }
        case DBC_CLEX_STRINGLIT_ESCAPE: {
            static const char chars[] = { '0', 'a', 'b', 'f', 'n', 'r', 't', 'v', '\\', '\'', '"', '?' };
            static const char esc[] = { '\0', '\a', '\b', '\f', '\n', '\r', '\t', '\v', '\\', '\'', '"', '?'};

            bool found = false;
            for (size_t i = 0; i < arraylen(chars); i++) {
                if (c == chars[i]) {
                    lexer->code = dbc_strbufAppend(&lexer->tokenBuffer, esc[i]);
                    found = true;
                    break;
                }
            }

            if (!found) {
                dbc_clexError(lexer, "Unrecognized escape sequence: \\{char}", c);
            }
            else {
                dbc_csrcDiscard(&lexer->input, 1);
                dbc_clexTransition(lexer, DBC_CLEX_STRINGLIT);
            }
            break;
        }
        case DBC_CLEX_CHARLIT: {
            if (c == '\\') {
                dbc_csrcDiscard(&lexer->input, 1);
                dbc_clexTransition(lexer, DBC_CLEX_CHARLIT_ESCAPE);
            }
            else if (c == '\'') {
                if (dbc_strlen(&lexer->tokenBuffer) > 1) {
                    dbc_clexError(lexer, "Char literal with more than one char?");
                    return;
                }

                dbc_clexEndToken(lexer, DBC_CTOK_CHARLIT);
                dbc_csrcDiscard(&lexer->input, 1);
                dbc_clexTransition(lexer, DBC_CLEX_BEGIN);
            }
            else {
                dbc_csrcAdvance(&lexer->input, 1, lexer->tokenActive ? &lexer->tokenBuffer : NULL);
            }
            break;
        }
        case DBC_CLEX_CHARLIT_ESCAPE: {
            static const char chars[] = { '0', 'a', 'b', 'f', 'n', 'r', 't', 'v', '\\', '\'', '"', '?' };
            static const char esc[] = { '\0', '\a', '\b', '\f', '\n', '\r', '\t', '\v', '\\', '\'', '"', '?'};

            bool found = false;
            for (size_t i = 0; i < arraylen(chars); i++) {
                if (c == chars[i]) {
                    lexer->code = dbc_strbufAppend(&lexer->tokenBuffer, esc[i]);
                    found = true;
                    break;
                }
            }

            if (!found) {
                dbc_clexError(lexer, "Unrecognized escape sequence: \\{char}", c);
            }
            else {
                dbc_csrcDiscard(&lexer->input, 1);
                dbc_clexTransition(lexer, DBC_CLEX_CHARLIT);
            }
            break;
        }
        case DBC_CLEX_IDENTIFIER: {
            if (c == '_' || dbc_isAlpha(c) || dbc_isNumber(c)) {
                dbc_csrcAdvance(&lexer->input, 1, lexer->tokenActive ? &lexer->tokenBuffer : NULL);
            }
            else {
                dbc_clexEndToken(lexer, DBC_CTOK_IDENTIFIER);
                dbc_clexTransition(lexer, DBC_CLEX_BEGIN);
            }
            break;
        }
        case DBC_CLEX_DECNUM: {
            if (dbc_isNumber(c)) {
                dbc_csrcAdvance(&lexer->input, 1, lexer->tokenActive ? &lexer->tokenBuffer : NULL);
            }
            else {
                static const char anyof[] = {
                    'u', 'U', 'l', 'L', 'f', 'F'
                };

                bool matches = false;
                dbc_matches(c, anyof, matches);

                if (matches) {
                    switch(c) {
                        case 'u':
                        case 'U':
                            lexer->tokenFlags |= DBC_CTOK_FLAG_UNSIGNED;
                            break;
                        case 'l':
                        case 'L':
                            lexer->tokenFlags |= (lexer->tokenFlags & DBC_CTOK_FLAG_LONG) ? DBC_CTOK_FLAG_LONG_LONG : DBC_CTOK_FLAG_LONG;
                            break;
                        case 'f':
                        case 'F':
                            lexer->tokenFlags |= DBC_CTOK_FLAG_FLOAT;
                            break;
                        default:
                            dbc_unreachable();
                    }

                    dbc_csrcDiscard(&lexer->input, 1);
                }
                else {
                    dbc_clexEndToken(lexer, DBC_CTOK_DECNUMBER);
                    dbc_clexTransition(lexer, DBC_CLEX_BEGIN);
                }
            }
            break;
        }
        case DBC_CLEX_INCLUDEPATH: {
            if (dbc_strlen(&lexer->tokenBuffer)) {
                dbc_csrcAdvance(&lexer->input, 1, lexer->tokenActive ? &lexer->tokenBuffer : NULL);

                if ((lexer->tokenBuffer.data[0] == '<' && c == '>') || (lexer->tokenBuffer.data[0] == '"' && c == '"')) {
                    dbc_clexEndToken(lexer, DBC_CTOK_INCLUDEPATH);
                    lexer->metaState = 0;
                    dbc_clexTransition(lexer, DBC_CLEX_BEGIN);
                }
            }
            else if (!dbc_isWhitespace(c)) {
                dbc_csrcAdvance(&lexer->input, 1, lexer->tokenActive ? &lexer->tokenBuffer : NULL);
            }
            else if (c == '\n' && dbc_csrcPeek(&lexer->input, -1) != '\\') {
                dbc_clexError(lexer, "Unterminated include path");
            }
            else {
                dbc_csrcDiscard(&lexer->input, 1);
            }
            break;
        }
        case DBC_CLEX_LINECOMMENT: {
            if (c == '\\') {
                if (dbc_csrcPeek(&lexer->input, 1) == '\n') {
                    lexer->code = dbc_strbufAppend(&lexer->tokenBuffer, '\n');
                }
                else {
                    dbc_csrcAdvance(&lexer->input, 1, lexer->tokenActive ? &lexer->tokenBuffer : NULL);
                }
            }
            else if (c == '\n' || c == '\0') {
                dbc_clexEndToken(lexer, DBC_CTOK_LINECOMMENT);
                dbc_clexTransition(lexer, DBC_CLEX_BEGIN);
            }
            else {
                dbc_csrcAdvance(&lexer->input, 1, lexer->tokenActive ? &lexer->tokenBuffer : NULL);
            }

            break;
        }
        case DBC_CLEX_BLOCKCOMMENT: {
            if (c == '*' && dbc_csrcPeek(&lexer->input, 1) == '/') {
                dbc_csrcAdvance(&lexer->input, 2, lexer->tokenActive ? &lexer->tokenBuffer : NULL);


                if (dbc_strbufStartsWith(&lexer->tokenBuffer, "/**") && !lexer->config.omitDocs) {
                    dbc_clexEndToken(lexer, DBC_CTOK_DOCCOMMENT);
                }
                else {
                    dbc_clexEndToken(lexer, DBC_CTOK_BLOCKCOMMENT);
                }


                dbc_clexTransition(lexer, DBC_CLEX_BEGIN);
            }
            else if (c == '\0') {
                dbc_clexEndToken(lexer, DBC_CTOK_BLOCKCOMMENT);
                dbc_clexTransition(lexer, DBC_CLEX_BEGIN);
            }
            else {
                dbc_csrcAdvance(&lexer->input, 1, lexer->tokenActive ? &lexer->tokenBuffer : NULL);
            }

            break;
        }
        default: {
            dbc_clexError(lexer, "Unhandled state: {char*}", dbc_clexStateName(lexer->state));
        }
    }
}


DBCOptCTokenArray dbc_clexStream(DBCCLexer* lexer, DBCOptStream* stream) {
    PARAM_CHECK(lexer && stream, return (DBCOptCTokenArray){ .code = ERR_ILLEGAL_PARAMS }; )
    PARAM_CHECK(stream->valid, return (DBCOptCTokenArray){ .code = ERR_OPT_INVALID }; )

    ErrorCode code;
    dbc_clexerReset(lexer);

    if ((code = dbc_csrcStreamInit(&lexer->input, stream, 11, lexer->a))) {
        return (DBCOptCTokenArray){ .code = code };
    }

    while (lexer->state != DBC_CLEX_HALT && !lexer->code) {
        dbc_clexProcess(lexer);
    }

    if (lexer->code) {
        DBCOptCTokenArray ret = {
            .code = lexer->code,
            .error = lexer->error
        };

        dbc_ctokensDeinit(&lexer->output);

        return ret;
    }

    return (DBCOptCTokenArray){
        .valid = true,
        .value = lexer->output
    };
}
