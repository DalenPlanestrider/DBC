#include "dbc/experimental/glslparser.h"
#include "dbc/math/math.h"
#include "dbc/core/log.h"

DBCOptGLSLTokenArray dbc_glslTokensClone(DBCGLSLTokenArray* array) {
    DBCGLSLTokenArray cpy = {
        .a = array->a,
        .count = array->count,
        .cap = array->cap,
    };

    cpy.tokens = dbc_alloc(cpy.a, array->count * sizeof(*cpy.tokens));
    if (!cpy.tokens) { return (DBCOptGLSLTokenArray){ .code = ERR_ALLOC_FAIL }; }

    memcpy(cpy.tokens, array->tokens, cpy.count * sizeof(*array->tokens));

    return (DBCOptGLSLTokenArray){
        .valid = true,
        .tokens = cpy
    };
}

DBCOptGLSLTokenArray dbc_glslTokensSlice(DBCGLSLTokenArray* array, size_t start, size_t length) {
    if (!array) { return (DBCOptGLSLTokenArray){ .code = ERR_ILLEGAL_PARAMS }; }
    if (start >= array->count) { return (DBCOptGLSLTokenArray){ .code = ERR_OUT_OF_BOUNDS}; }

    size_t remain = array->count - start;
    if (length > remain) { return (DBCOptGLSLTokenArray){ .code = ERR_OUT_OF_BOUNDS}; }

    DBCGLSLTokenArray cpy = {
        .a = array->a,
        .count = length,
        .cap = length
    };

    cpy.tokens = dbc_alloc(cpy.a, length * sizeof(*cpy.tokens));
    if (!cpy.tokens) { return (DBCOptGLSLTokenArray){ .code = ERR_ALLOC_FAIL }; }

    memcpy(cpy.tokens, array->tokens + start, length * sizeof(*array->tokens));

    return (DBCOptGLSLTokenArray){
        .valid = true,
        .tokens = cpy
    };
}



ErrorCode dbc_glslLexerInit(DBCGLSLLexer* lexer, DBCGLSLCompiler* compiler) {
    ErrorCode code = ERR_SUCCESS;
    memset(lexer, 0, sizeof(*lexer));


    lexer->compiler = compiler;
    lexer->alloc = (DBCAllocator*)&compiler->arena;

    lexer->tokenBuf = dbc_strbufInit(dbc_globalAllocator());

    return ERR_SUCCESS;
}

void dbc_glslLexerDeinit(DBCGLSLLexer* lexer) {
    dbc_strbufDeinit(&lexer->tokenBuf);
    memset(lexer, 0, sizeof(*lexer));
}


ErrorCode dbc_glslPopToken(DBCGLSLLexer* lexer, DBCGLSLTokenArray* tokens, DBCGLSLTokenType type) {
    DBCGLSLToken* tok = dbc_alloc(lexer->alloc, sizeof(DBCGLSLToken));
    if (!tok) { return ERR_ALLOC_FAIL; }
    memset(tok, 0, sizeof(*tok));

    tok->spelling = dbc_strdup(lexer->alloc, &lexer->tokenBuf);
    if (!tok->spelling) { return ERR_ALLOC_FAIL; }

    dbc_strbufClear(&lexer->tokenBuf);

    tok->type = type;
    tok->line = lexer->line;
    tok->col = lexer->col;

    if (tokens->count >= tokens->cap) {
        dbc_vecExpand(tokens->a, tokens->tokens, tokens->cap) else {
            return ERR_ALLOC_FAIL;
        }
    }

    tokens->tokens[tokens->count++] = tok;
    return ERR_SUCCESS;
}

ErrorCode dbc_glslOneshotToken(DBCGLSLLexer* lexer, DBCGLSLTokenArray* tokens, char* spelling, size_t len, DBCGLSLTokenType type) { 
    DBCGLSLToken* tok = dbc_alloc(lexer->alloc, sizeof(DBCGLSLToken));
    if (!tok) { return ERR_ALLOC_FAIL; }
    memset(tok, 0, sizeof(*tok));

    strview v = dbc_strviewSlice(spelling, 0, len);
    tok->spelling = dbc_strdup(lexer->alloc, v);
    if (!tok->spelling) { return ERR_ALLOC_FAIL; }

    dbc_strbufClear(&lexer->tokenBuf);

    tok->type = type;
    tok->col = lexer->col;
    tok->line = lexer->line;

    if (tokens->count >= tokens->cap) {
        dbc_vecExpand(tokens->a, tokens->tokens, tokens->cap) else {
            return ERR_ALLOC_FAIL;
        }
    }

    tokens->tokens[tokens->count++] = tok;
    return ERR_SUCCESS;
}

DBCOptGLSLTokenArray dbc_glslLexerLexStream(DBCGLSLLexer* lexer, DBCOptStream* stream) {
    ErrorCode code = ERR_SUCCESS;
    DBCOptNumber oread;

    bool escaped = false;

    DBCGLSLTokenArray tokens = {
        .a = lexer->alloc
    };

    char chunk[512];

    #define LOOKAHEAD 3

    oread = dbc_streamRead(stream, chunk, sizeof(chunk));
    if (!oread.valid) { goto error; }

    do {
        size_t i = 0;
        while(i < MIN(arraylen(chunk) - LOOKAHEAD, oread.val.size) && lexer->state != DBC_GLSL_STATE_HALT) {
            size_t eatLength = 1;


            switch (lexer->state) {
                case DBC_GLSL_STATE_HALT: break;
                case DBC_GLSL_STATE_BEGIN: {
                    if (dbc_isWhitespace(chunk[i])) { break; }
                    else if (chunk[i] == '_' || dbc_isAlpha(chunk[i])) {
                        dbc_strbufAppend(&lexer->tokenBuf, chunk[i]);
                        lexer->state = DBC_GLSL_STATE_IDENTIFIER;
                    }
                    else if (dbc_isNumber(chunk[i])) {
                        dbc_strbufAppend(&lexer->tokenBuf, chunk[i]);
                        lexer->state = DBC_GLSL_STATE_NUMBER;
                    }
                    else if (chunk[i] == '(') { dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_LPAREN); }
                    else if (chunk[i] == ')') { dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_RPAREN); }
                    else if (chunk[i] == '{') { dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_LCURLY); }
                    else if (chunk[i] == '}') { dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_RCURLY); }
                    else if (chunk[i] == '[') { dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_LSQUARE); }
                    else if (chunk[i] == ']') { dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_RSQUARE); }
                    else if (chunk[i] == ',') { dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_COMMA); }
                    else if (chunk[i] == ':') { dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_COLON); }
                    else if (chunk[i] == ';') { dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_SEMICOLON); }
                    else if (chunk[i] == '?') { dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_TERNARY); }
                    else if (chunk[i] == '#') { 
                        dbc_strbufAppend(&lexer->tokenBuf, chunk[i]);
                        lexer->state = DBC_GLSL_STATE_DIRECTIVE;
                    }
                    else if (chunk[i] == '!') {
                        if (chunk[i+1] == '=') {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 2, DBC_GLSL_TOKEN_NEQUAL); 
                            eatLength = 2;
                        }
                        else {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_LNOT); 
                        }
                    }
                    else if (chunk[i] == '.') {
                        if (dbc_isNumber(chunk[i+1])) {
                            dbc_strbufAppend(&lexer->tokenBuf, chunk[i]);
                            lexer->state = DBC_GLSL_STATE_NUMBER;
                        }
                        else {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_DOT); 
                        }
                    }
                    else if (chunk[i] == '+') {
                        if (chunk[i+1] == '+') {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 2, DBC_GLSL_TOKEN_INCREMENT); 
                            eatLength = 2;
                        }
                        else if (chunk[i+1] == '=') {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 2, DBC_GLSL_TOKEN_PLUS_ASSIGN); 
                            eatLength = 2;
                        }
                        else {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_PLUS); 
                        }
                    }
                    else if (chunk[i] == '-') {
                        if (chunk[i+1] == '-') {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 2, DBC_GLSL_TOKEN_DECREMENT); 
                            eatLength = 2;
                        }
                        else if (chunk[i+1] == '=') {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 2, DBC_GLSL_TOKEN_MINUS_ASSIGN); 
                            eatLength = 2;
                        }
                        else {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_MINUS); 
                        }
                    }
                    else if (chunk[i] == '/') {
                        if (chunk[i+1] == '/' || chunk[i+1] == '*') {
                            dbc_strbufAppend(&lexer->tokenBuf, chunk[i]);
                            dbc_strbufAppend(&lexer->tokenBuf, chunk[i+1]);
                            eatLength = 2;
                            lexer->state = DBC_GLSL_STATE_COMMENT;
                        }
                        else if (chunk[i+1] == '=') {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 2, DBC_GLSL_TOKEN_DIV_ASSIGN); 
                            eatLength = 2;
                        }
                        else {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_DIV); 
                        }
                    }
                    else if (chunk[i] == '*') {
                        if (chunk[i+1] == '=') {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 2, DBC_GLSL_TOKEN_MUL_ASSIGN); 
                            eatLength = 2;
                        }
                        else {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_MUL); 
                        }
                    }
                    else if (chunk[i] == '%') {
                        if (chunk[i+1] == '=') {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 2, DBC_GLSL_TOKEN_MOD_ASSIGN); 
                            eatLength = 2;
                        }
                        else {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_MOD); 
                        }
                    }
                    else if (chunk[i] == '=') {
                        if (chunk[i+1] == '=') {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 2, DBC_GLSL_TOKEN_EQUAL); 
                            eatLength = 2;
                        }
                        else {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_ASSIGN); 
                        }
                    }
                    else if (chunk[i] == '>') {
                        if (chunk[i+1] == '>') {
                            if (chunk[i+2] == '=') {
                                dbc_glslOneshotToken(lexer, &tokens, chunk+i, 3, DBC_GLSL_TOKEN_RSHIFT_ASSIGN); 
                                eatLength = 3;
                            }
                            else {
                                dbc_glslOneshotToken(lexer, &tokens, chunk+i, 2, DBC_GLSL_TOKEN_RSHIFT); 
                                eatLength = 2;
                            }
                        }
                        else if (chunk[i+1] == '=') {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 2, DBC_GLSL_TOKEN_GEQUAL); 
                            eatLength = 2;
                        }
                        else {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_GREATER); 
                        }
                    }
                    else if (chunk[i] == '<') {
                        if (chunk[i+1] == '<') {
                            if (chunk[i+2] == '=') {
                                dbc_glslOneshotToken(lexer, &tokens, chunk+i, 3, DBC_GLSL_TOKEN_LSHIFT_ASSIGN); 
                                eatLength = 3;
                            }
                            else {
                                dbc_glslOneshotToken(lexer, &tokens, chunk+i, 2, DBC_GLSL_TOKEN_LSHIFT); 
                                eatLength = 2;
                            }
                        }
                        else if (chunk[i+1] == '=') {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 2, DBC_GLSL_TOKEN_LEQUAL); 
                            eatLength = 2;
                        }
                        else {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_LESS); 
                        }
                    }
                    else if (chunk[i] == '|') {
                        if (chunk[i+1] == '|') {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 2, DBC_GLSL_TOKEN_LOR); 
                            eatLength = 2;
                        }
                        else {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_BOR); 
                        }
                    }
                    else if (chunk[i] == '&') {
                        if (chunk[i+1] == '&') {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 2, DBC_GLSL_TOKEN_LAND); 
                            eatLength = 2;
                        }
                        else {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_BAND); 
                        }
                    }
                    else if (chunk[i] == '^') {
                        if (chunk[i+1] == '^') {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 2, DBC_GLSL_TOKEN_LXOR); 
                        }
                        else if (chunk[i+1] == '=') {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 2, DBC_GLSL_TOKEN_BXOR_ASSIGN); 
                            eatLength = 2;
                        }
                        else {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_BXOR); 
                        }
                    }
                    else if (chunk[i] == '~') {
                        if (chunk[i+1] == '=') {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 2, DBC_GLSL_TOKEN_BNOT_ASSIGN); 
                            eatLength = 2;
                        }
                        else {
                            dbc_glslOneshotToken(lexer, &tokens, chunk+i, 1, DBC_GLSL_TOKEN_BNOT); 
                        }
                    }
                    else if (chunk[i] == '\0') {
                        lexer->state = DBC_GLSL_STATE_HALT;
                    }
                    else {
                        code = ERR_PARSE_FAIL;
                        lexer->state = DBC_GLSL_STATE_HALT;
                    }
                } break;
                case DBC_GLSL_STATE_IDENTIFIER: {
                    if (chunk[i] != '_' && !dbc_isAlpha(chunk[i]) && !dbc_isNumber(chunk[i])) {
                        try(dbc_glslPopToken(lexer, &tokens, DBC_GLSL_TOKEN_IDENTIFIER)) { goto error; }
                        lexer->state = DBC_GLSL_STATE_BEGIN;
                        continue;
                    }
                    else {
                        dbc_strbufAppend(&lexer->tokenBuf, chunk[i]);
                    }
                } break;
                case DBC_GLSL_STATE_DIRECTIVE: {
                    if (chunk[i] == '\n') {
                        if (dbc_strbufEndsWithChar(&lexer->tokenBuf, '\\')) {
                            dbc_strbufAppend(&lexer->tokenBuf, chunk[i]);
                        }
                        else {
                            try(dbc_glslPopToken(lexer, &tokens, DBC_GLSL_TOKEN_DIRECTIVE)) { goto error; }
                            lexer->state = DBC_GLSL_STATE_BEGIN;
                        }
                    }
                    else {
                        dbc_strbufAppend(&lexer->tokenBuf, chunk[i]);
                    }
                } break;
                case DBC_GLSL_STATE_COMMENT: {
                    if (lexer->tokenBuf.data[1] == '/') {
                        if (chunk[i] == '\n') {
                            if (dbc_strbufEndsWithChar(&lexer->tokenBuf, '\\')) {
                                dbc_strbufAppend(&lexer->tokenBuf, chunk[i]);
                            }
                            else {
                                try(dbc_glslPopToken(lexer, &tokens, DBC_GLSL_TOKEN_COMMENT)) { goto error; }
                                lexer->state = DBC_GLSL_STATE_BEGIN;
                            }
                        }
                    }
                    else if (lexer->tokenBuf.data[1] == '*') {
                        if (chunk[i] == '*' && chunk[i+1] == '/') {
                            try(dbc_glslPopToken(lexer, &tokens, DBC_GLSL_TOKEN_COMMENT)) { goto error; }
                            lexer->state = DBC_GLSL_STATE_BEGIN;
                        }
                    }
                    else {
                        lexer->state = DBC_GLSL_STATE_HALT;
                    }
                } break;
                case DBC_GLSL_STATE_NUMBER: {
                    bool flags[] = {
                        chunk[i] == '.',
                        chunk[i] == 'f',
                        chunk[i] == 'x', // hexidecimal, 0x1234
                        chunk[i] == 'h', // half precision floats, like 0.3hf
                        chunk[i] == 'd',
                        dbc_isNumber(chunk[i])
                    };

                    if (dbc_anyBool(flags)) {
                        dbc_strbufAppend(&lexer->tokenBuf, chunk[i]);
                    }
                    else {
                        try(dbc_glslPopToken(lexer, &tokens, DBC_GLSL_TOKEN_NUMBER)) { goto error; }
                        lexer->state = DBC_GLSL_STATE_BEGIN;
                        continue;
                    }
                } break;
            }

            if (chunk[i] == '\n') {
                lexer->col = 0;
                lexer->line++;
            }
            else {
                lexer->col += eatLength;
            }

            i += eatLength;
        }

        memcpy(chunk, chunk + sizeof(chunk) - LOOKAHEAD, LOOKAHEAD);
        oread = dbc_streamRead(stream, chunk + LOOKAHEAD, sizeof(chunk) - LOOKAHEAD);
    } while(dbc_streamValidRead(oread) && lexer->state != DBC_GLSL_STATE_HALT);

    #undef LOOKAHEAD

    if (!dbc_strbufEmpty(&lexer->tokenBuf)) {
        switch(lexer->state) {
            case DBC_GLSL_STATE_HALT:
            case DBC_GLSL_STATE_BEGIN: 
                DBC_WARN("Leftover token data of unknown type, dropping chars: {strbuf*}", &lexer->tokenBuf);
                break;
            case DBC_GLSL_STATE_IDENTIFIER:
                try(dbc_glslPopToken(lexer, &tokens, DBC_GLSL_TOKEN_IDENTIFIER)) { goto error; }
                break;
            case DBC_GLSL_STATE_DIRECTIVE:
                try(dbc_glslPopToken(lexer, &tokens, DBC_GLSL_TOKEN_DIRECTIVE)) { goto error; }
                break;
            case DBC_GLSL_STATE_COMMENT:
                try(dbc_glslPopToken(lexer, &tokens, DBC_GLSL_TOKEN_COMMENT)) { goto error; }
                break;
            case DBC_GLSL_STATE_NUMBER:
                try(dbc_glslPopToken(lexer, &tokens, DBC_GLSL_TOKEN_NUMBER)) { goto error; }
                break;
        }
    }


error:
    return (DBCOptGLSLTokenArray){
        .code = code,
        .valid = code == ERR_SUCCESS,
        .tokens = tokens
    };
}

DBCOptGLSLTokenArray dbc_glslLexerLexText(DBCGLSLLexer* lexer, strview text) {
    DBCOptSStream sstream = dbc_sstreamFromStrviewPtr(&text);
    return dbc_glslLexerLexStream(lexer, (DBCOptStream*)&sstream);
}

const char* dbc_glslTokenTypeName(DBCGLSLTokenType type) {
    switch (type) {
        case DBC_GLSL_TOKEN_NONE: return "DBC_GLSL_TOKEN_NONE";
        case DBC_GLSL_TOKEN_IDENTIFIER: return "DBC_GLSL_TOKEN_IDENTIFIER";
        case DBC_GLSL_TOKEN_DIRECTIVE: return "DBC_GLSL_TOKEN_DIRECTIVE";
        case DBC_GLSL_TOKEN_COMMENT: return "DBC_GLSL_TOKEN_COMMENT";
        case DBC_GLSL_TOKEN_NUMBER: return "DBC_GLSL_TOKEN_NUMBER";
        case DBC_GLSL_TOKEN_LPAREN: return "DBC_GLSL_TOKEN_LPAREN";
        case DBC_GLSL_TOKEN_RPAREN: return "DBC_GLSL_TOKEN_RPAREN";
        case DBC_GLSL_TOKEN_LSQUARE: return "DBC_GLSL_TOKEN_LSQUARE";
        case DBC_GLSL_TOKEN_RSQUARE: return "DBC_GLSL_TOKEN_RSQUARE";
        case DBC_GLSL_TOKEN_LCURLY: return "DBC_GLSL_TOKEN_LCURLY";
        case DBC_GLSL_TOKEN_RCURLY: return "DBC_GLSL_TOKEN_RCURLY";
        case DBC_GLSL_TOKEN_DOT: return "DBC_GLSL_TOKEN_DOT";
        case DBC_GLSL_TOKEN_COMMA: return "DBC_GLSL_TOKEN_COMMA";
        case DBC_GLSL_TOKEN_SEMICOLON: return "DBC_GLSL_TOKEN_SEMICOLON";
        case DBC_GLSL_TOKEN_COLON: return "DBC_GLSL_TOKEN_COLON";
        case DBC_GLSL_TOKEN_TERNARY: return "DBC_GLSL_TOKEN_TERNARY";
        case DBC_GLSL_TOKEN_INCREMENT: return "DBC_GLSL_TOKEN_INCREMENT";
        case DBC_GLSL_TOKEN_DECREMENT: return "DBC_GLSL_TOKEN_DECREMENT";
        case DBC_GLSL_TOKEN_PLUS: return "DBC_GLSL_TOKEN_PLUS";
        case DBC_GLSL_TOKEN_MINUS: return "DBC_GLSL_TOKEN_MINUS";
        case DBC_GLSL_TOKEN_DIV: return "DBC_GLSL_TOKEN_DIV";
        case DBC_GLSL_TOKEN_MUL: return "DBC_GLSL_TOKEN_MUL";
        case DBC_GLSL_TOKEN_MOD: return "DBC_GLSL_TOKEN_MOD";
        case DBC_GLSL_TOKEN_PLUS_ASSIGN: return "DBC_GLSL_TOKEN_PLUS_ASSIGN";
        case DBC_GLSL_TOKEN_MINUS_ASSIGN: return "DBC_GLSL_TOKEN_MINUS_ASSIGN";
        case DBC_GLSL_TOKEN_DIV_ASSIGN: return "DBC_GLSL_TOKEN_DIV_ASSIGN";
        case DBC_GLSL_TOKEN_MUL_ASSIGN: return "DBC_GLSL_TOKEN_MUL_ASSIGN";
        case DBC_GLSL_TOKEN_MOD_ASSIGN: return "DBC_GLSL_TOKEN_MOD_ASSIGN";
        case DBC_GLSL_TOKEN_ASSIGN: return "DBC_GLSL_TOKEN_ASSIGN";
        case DBC_GLSL_TOKEN_EQUAL: return "DBC_GLSL_TOKEN_EQUAL";
        case DBC_GLSL_TOKEN_NEQUAL: return "DBC_GLSL_TOKEN_NEQUAL";
        case DBC_GLSL_TOKEN_GEQUAL: return "DBC_GLSL_TOKEN_GEQUAL";
        case DBC_GLSL_TOKEN_LEQUAL: return "DBC_GLSL_TOKEN_LEQUAL";
        case DBC_GLSL_TOKEN_LESS: return "DBC_GLSL_TOKEN_LESS";
        case DBC_GLSL_TOKEN_GREATER: return "DBC_GLSL_TOKEN_GREATER";
        case DBC_GLSL_TOKEN_LNOT: return "DBC_GLSL_TOKEN_LNOT";
        case DBC_GLSL_TOKEN_LAND: return "DBC_GLSL_TOKEN_LAND";
        case DBC_GLSL_TOKEN_LOR: return "DBC_GLSL_TOKEN_LOR";
        case DBC_GLSL_TOKEN_BNOT: return "DBC_GLSL_TOKEN_BNOT";
        case DBC_GLSL_TOKEN_BAND: return "DBC_GLSL_TOKEN_BAND";
        case DBC_GLSL_TOKEN_BOR: return "DBC_GLSL_TOKEN_BOR";
        case DBC_GLSL_TOKEN_BXOR: return "DBC_GLSL_TOKEN_BXOR";
        case DBC_GLSL_TOKEN_BNOT_ASSIGN: return "DBC_GLSL_TOKEN_BNOT_ASSIGN";
        case DBC_GLSL_TOKEN_BAND_ASSIGN: return "DBC_GLSL_TOKEN_BAND_ASSIGN";
        case DBC_GLSL_TOKEN_BOR_ASSIGN: return "DBC_GLSL_TOKEN_BOR_ASSIGN";
        case DBC_GLSL_TOKEN_BXOR_ASSIGN: return "DBC_GLSL_TOKEN_BXOR_ASSIGN";
        case DBC_GLSL_TOKEN_LSHIFT: return "DBC_GLSL_TOKEN_LSHIFT";
        case DBC_GLSL_TOKEN_RSHIFT: return "DBC_GLSL_TOKEN_RSHIFT";
        case DBC_GLSL_TOKEN_LSHIFT_ASSIGN: return "DBC_GLSL_TOKEN_LSHIFT_ASSIGN";
        case DBC_GLSL_TOKEN_RSHIFT_ASSIGN: return "DBC_GLSL_TOKEN_RSHIFT_ASSIGN";
        default: return "Unknown token type";
    }
}

#define tryparse(production) code = (production(parser)); if (code != ERR_SUCCESS && code != ERR_NO_MATCH) { return code; } if (code == ERR_SUCCESS)  

DBCGLSLToken* dbc_glslParserPeekToken(DBCGLSLParser* parser, size_t dist) {
    size_t tgt = parser->index + dist;
    if (tgt >= parser->input.count) {
        static DBCGLSLToken defaultToken = {
            .type = DBC_GLSL_TOKEN_NONE
        };

        return &defaultToken;
    }

    return parser->input.tokens[tgt];
}

DBCGLSLASTNode* dbc_glslParserNode(DBCGLSLParser* parser) {
    DBCGLSLASTNode* node = dbc_alloc(parser->a, sizeof(DBCGLSLASTNode));
    if (!node) {
        DBC_WARN("GLSL compiler failed to allocate node");
        return node;
    }

    if (parser->nodeCount >= parser->nodeCap) {
        dbc_vecExpand(parser->a, parser->nodeStack, parser->nodeCap) else {
            DBC_ERROR("GLSL compiler failed to resize node stack");
            return NULL;
        }
    }

    memset(node, 0, sizeof(*node));
    parser->nodeStack[parser->nodeCount++] = node;

    return node;
}

DBCGLSLASTNode* dbc_glslParserPeekNode(DBCGLSLParser* parser, size_t dist) {
    if (dist > parser->nodeCount) { return NULL; }

    return parser->nodeStack[parser->nodeCount - dist];
}

ErrorCode dbc_glslParserAppendNodeChildren(DBCGLSLParser* parser, DBCGLSLASTNode* base, DBCGLSLASTNode** children, size_t count) {
    if (!base->children) {
        base->children = dbc_alloc(parser->a, count * sizeof(*parser->nodeStack));
        if (!base->children) {
            return ERR_ALLOC_FAIL;
        }

        base->childCount = count;
        base->childCap = count;
    }
    else {
        dbc_vecExpand(parser->a, base->children, base->childCap) else {
            return ERR_ALLOC_FAIL;
        }

        DBCGLSLASTNode** copyPoint = base->children + base->childCount;
        memcpy(copyPoint, children, count * sizeof(*children));
    }
    
    return ERR_SUCCESS;
}

DBCGLSLASTNode* dbc_glslParserPopChildrenToNewNode(DBCGLSLParser* parser, size_t count) {
    if (count > parser->nodeCount) {
        DBC_WARN("GLSL compiler requested to pop more nodes than are available");
        return NULL;
    }

    DBCGLSLASTNode* node = dbc_alloc(parser->a, sizeof(DBCGLSLASTNode));
    if (!node) {
        DBC_WARN("GLSL compiler failed to allocate node");
        return NULL;
    }

    memset(node, 0, sizeof(*node));

    node->children = dbc_alloc(parser->a, count * sizeof(*parser->nodeStack));
    if (!node->children) {
        DBC_WARN("GLSL compiler failed to allocate node children array");
        return NULL;
    }

    node->childCount = count;
    node->childCap = count;

    DBCGLSLASTNode** nodeptr = &parser->nodeStack[parser->nodeCount - count];
    
    memcpy(node->children, nodeptr, count * sizeof(*parser->nodeStack));
    parser->nodeCount -= count;

    return node;
}

DBCGLSLASTNode* dbc_glslParserPopNode(DBCGLSLParser* parser) {
    if (parser->nodeCount == 0) { return NULL; }

    DBCGLSLASTNode* node = parser->nodeStack[parser->nodeCount--];
    return node;
}





#define DBC_GLSL_ERR(...) DBC_ERROR(__VA_ARGS__)





ErrorCode dbc_glslTryParseVariableIdentifier(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParsePrimaryExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParsePostfixExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseIntegerExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseFunctionCall(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseFunctionCallOrMethod(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseFunctionCallGeneric(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseFunctionCallHeaderNoParameters(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseFunctionCallHeaderWithParameters(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseFunctionCallHeader(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseFunctionIdentifier(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseUnaryExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseUnaryOperator(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseMultiplicativeExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseAdditiveExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseShiftExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseRelationalExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseEqualityExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseAndExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseExclusiveOrExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseInclusiveOrExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseLogicalAndExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseLogicalXorExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseLogicalOrExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseConditionalExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseAssignmentExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseConstantExpression(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseDeclaration(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseIdentifierList(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseFunctionPrototype(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseFunctionDeclarator(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseFunctionHeaderWithParameters(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseFunctionHeader(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseParameterDeclarator(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseParameterDeclaration(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseParameterTypeSpecifier(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseInitDeclaratorList(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseSingleDeclaration(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseFullySpecifiedType(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseInvariantQualifier(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseInterpolationQualifier(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseLayoutQualifier(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseLayoutQualifierIdList(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseLayoutQualifierId(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParsePreciseQualifier(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseTypeQualifier(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseSingleTypeQualifier(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseStorageQualifier(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseTypeNameList(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseTypeSpecifier(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseArraySpecifier(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseTypeSpecifierNonarray(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParsePrecisionQualifier(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseStructSpecifier(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseStructDeclarationList(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseStructDeclaration(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseStructDeclaratorList(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseStructDeclarator(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseInitializer(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseInitializerList(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseDeclarationStatement(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseStatement(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseSimpleStatement(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseCompoundStatement(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseStatementNoNewScope(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseStatementList(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseExpressionStatement(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseSelectionStatement(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseSelectionRestStatement(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseCondition(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseSwitchStatement(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseSwitchStatementList(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseCaseLabel(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseIterationStatement(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseForInitStatement(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseConditionopt(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseJumpStatement(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseTranslationUnit(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseExternalDeclaration(DBCGLSLParser* parser);
ErrorCode dbc_glslTryParseFunctionDefinition(DBCGLSLParser* parser);


ErrorCode dbc_glslTryParseVariableIdentifier(DBCGLSLParser* parser) {
    DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

    if (tok->type == DBC_GLSL_TOKEN_IDENTIFIER) {
        DBCGLSLASTNode* node = dbc_glslParserNode(parser);
        node->type = DBC_GLSL_AST_VAR_IDENTIFIER;
        node->as.var_identifier.token = tok;

        return ERR_SUCCESS;
    }
    else {
        return ERR_NO_MATCH;
    }
}

ErrorCode dbc_glslTryParsePrimaryExpression(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    tryparse(dbc_glslTryParseVariableIdentifier) {
        return code;
    }

    DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

    if (tok->type == DBC_GLSL_TOKEN_NUMBER) {
        if (dbc_strprefix(tok->spelling, "0x")) {
            return ERR_NOT_IMPLEMENTED;
        }
        else if (dbc_strsuffix(tok->spelling, "d")) {
            strview slice = dbc_strviewSlice(tok->spelling, 0, tok->spelling->len - 1);

            DBCOptNumberParse oparse = dbc_strToDouble(slice);

            if (!oparse.valid) {
                DBC_GLSL_ERR("Failed to parse what looks like a double literal {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }

            DBCGLSLASTNode* node = dbc_glslParserNode(parser);
            node->type = DBC_GLSL_AST_DOUBLE_LITERAL;
            node->as.double_literal.token = tok;
            node->as.double_literal.value = oparse.value.f64;
        }
        else if (dbc_strsuffix(tok->spelling, "f")) {
            strview slice = dbc_strviewSlice(tok->spelling, 0, tok->spelling->len - 1);

            DBCOptNumberParse oparse = dbc_strToFloat(slice);

            if (!oparse.valid) {
                DBC_GLSL_ERR("Failed to parse what looks like a float literal {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }

            DBCGLSLASTNode* node = dbc_glslParserNode(parser);
            node->type = DBC_GLSL_AST_FLOAT_LITERAL;
            node->as.float_literal.token = tok;
            node->as.float_literal.value = oparse.value.f32;
        }
        else if (dbc_strsuffix(tok->spelling, "hf")) {
            strview slice = dbc_strviewSlice(tok->spelling, 0, tok->spelling->len - 2);

            DBCOptNumberParse oparse = dbc_strToFloat(slice);

            if (!oparse.valid) {
                DBC_GLSL_ERR("Failed to parse what looks like a half literal {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }

            DBCGLSLASTNode* node = dbc_glslParserNode(parser);
            node->type = DBC_GLSL_AST_HALF_LITERAL;
            node->as.half_literal.token = tok;
            node->as.half_literal.value = oparse.value.f32;
        }
        else if (dbc_strcontains(tok->spelling, ".")) {
            DBCOptNumberParse oparse = dbc_strToFloat(dbc_strviewFrom(tok->spelling));

            if (!oparse.valid) {
                DBC_GLSL_ERR("Failed to parse what looks like a float literal {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }

            DBCGLSLASTNode* node = dbc_glslParserNode(parser);
            node->type = DBC_GLSL_AST_FLOAT_LITERAL;
            node->as.float_literal.token = tok;
            node->as.float_literal.value = oparse.value.f32;
        }
        else {
            DBCOptNumberParse oparse = dbc_strToI64(dbc_strviewFrom(tok->spelling));

            if (!oparse.valid) {
                DBC_GLSL_ERR("Failed to parse what looks like an int literal {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }

            DBCGLSLASTNode* node = dbc_glslParserNode(parser);
            node->type = DBC_GLSL_AST_INT_LITERAL;
            node->as.int_literal.token = tok;
            node->as.int_literal.value = oparse.value.i64;
        }
    }
    else if (dbc_strequal(tok->spelling, "true")) {
        DBCGLSLASTNode* node = dbc_glslParserNode(parser);
        node->type = DBC_GLSL_AST_BOOL_LITERAL;
        node->as.bool_literal.value = true;

        return ERR_SUCCESS;
    }
    else if (dbc_strequal(tok->spelling, "false")) {
        DBCGLSLASTNode* node = dbc_glslParserNode(parser);
        node->type = DBC_GLSL_AST_BOOL_LITERAL;
        node->as.bool_literal.value = false;

        return ERR_SUCCESS;
    }
    else if (tok->type == DBC_GLSL_TOKEN_LPAREN) {
        size_t start_index = parser->index;

        parser->index++;

        tryparse(dbc_glslTryParseExpression) {} else { parser->index = start_index; return ERR_NO_MATCH; }

        tok = dbc_glslParserPeekToken(parser, 0);

        if (tok->type == DBC_GLSL_TOKEN_RPAREN) {
            parser->index++;
        }
        else{
            parser->index = start_index;
            return ERR_NO_MATCH;
        }

        return ERR_SUCCESS;
    }
    else {
        return ERR_NO_MATCH;
    }

    return ERR_UNREACHABLE;
}

ErrorCode dbc_glslTryParsePostfixExpression(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    size_t starting = parser->nodeCount;

    // Basic variable-like expression
    tryparse(dbc_glslTryParsePrimaryExpression) { /* matched */ } else { return code; }

    DBC_ASSERT(parser->nodeCount = starting + 1, "Expected a node from primary expression");
   
    size_t savedIndex = parser->index;

    bool running = true;

    while (running) {
        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

        switch(tok->type) {
            case DBC_GLSL_TOKEN_LSQUARE: { // Array expressions, like arr[5]
                parser->index++;

                tryparse(dbc_glslTryParseIntegerExpression) {
                    DBC_ASSERT(parser->nodeCount = starting + 2, "Expected a node from integer expression");

                    tok = dbc_glslParserPeekToken(parser, 0);

                    if (tok->type != DBC_GLSL_TOKEN_RSQUARE) {
                        DBC_GLSL_ERR("Postfix array expresion does not have closing square bracket at line:col {size_t}:{size_t}", tok->line, tok->col);
                        return ERR_PARSE_FAIL;
                    }

                    parser->index++;

                    DBCGLSLASTNode* arrayAccess = dbc_glslParserPopChildrenToNewNode(parser, 2);
                    arrayAccess->type = DBC_GLSL_AST_ARRAY_ACCESS;
                }
                else {
                    DBC_GLSL_ERR("Postfix expression looks like an array, but doesn't contain a number line:col {size_t}:{size_t}", tok->line, tok->col);
                    return ERR_PARSE_FAIL;
                }
            } break;
            case DBC_GLSL_TOKEN_DOT: { // field access, like var.field
                parser->index++;

                tok = dbc_glslParserPeekToken(parser, 0);

                if (tok->type != DBC_GLSL_TOKEN_IDENTIFIER) {
                    DBC_GLSL_ERR("Postfix expression looks like a field accessor, but isn't followed by an identifer line:col {size_t}:{size_t}", tok->line, tok->col);
                    return ERR_PARSE_FAIL;
                }

                DBCGLSLASTNode* ident = dbc_glslParserNode(parser);
                ident->type = DBC_GLSL_AST_FIELD_IDENTIFIER;
                ident->as.field_identifer.token = tok;

                DBCGLSLASTNode* fieldAccess = dbc_glslParserPopChildrenToNewNode(parser, 2);
                fieldAccess->type = DBC_GLSL_AST_FIELD_ACCESS;
            } break;
            case DBC_GLSL_TOKEN_INCREMENT: { // increment, like var++
                parser->index++;

                DBCGLSLASTNode* inc = dbc_glslParserPopChildrenToNewNode(parser, 1);
                inc->type = DBC_GLSL_AST_INCREMENT;
            } break;
            case DBC_GLSL_TOKEN_DECREMENT: { // decrement, like var--
                parser->index++;

                DBCGLSLASTNode* dec = dbc_glslParserPopChildrenToNewNode(parser, 1);
                dec->type = DBC_GLSL_AST_DECREMENT;
            } break;

            default: running = false;
        }
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_glslTryParseIntegerExpression(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    tryparse(dbc_glslTryParseExpression) {
        return code;
    }
    else {
        return ERR_NO_MATCH;
    }
}

ErrorCode dbc_glslTryParseFunctionCall(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    tryparse(dbc_glslTryParseFunctionCallOrMethod) {
        return code;
    }
    else {
        return ERR_NO_MATCH;
    }
}

ErrorCode dbc_glslTryParseFunctionCallOrMethod(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    tryparse(dbc_glslTryParseFunctionCallGeneric) {
        return code;
    }
    else {
        return ERR_NO_MATCH;
    }
}

ErrorCode dbc_glslTryParseFunctionCallGeneric(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    size_t nodeCount = parser->nodeCount;

    tryparse(dbc_glslTryParseFunctionCallHeaderWithParameters) {
        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

        if (tok->type != DBC_GLSL_TOKEN_RPAREN) {
            DBC_GLSL_ERR("Function call argument list is not closed line:col - {size_t}:{size_t}", tok->line, tok->col);
            return ERR_PARSE_FAIL;
        }

        size_t produced = parser->nodeCount - nodeCount;

        DBCGLSLASTNode* funcCall = dbc_glslParserPopChildrenToNewNode(parser, produced);
        funcCall->type = DBC_GLSL_AST_FUNC_CALL;

        return ERR_SUCCESS;
    }
    
    tryparse(dbc_glslTryParseFunctionCallHeaderNoParameters) {
        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

        if (tok->type != DBC_GLSL_TOKEN_RPAREN) {
            DBC_GLSL_ERR("Function call argument list is not closed line:col - {size_t}:{size_t}", tok->line, tok->col);
            return ERR_PARSE_FAIL;
        }

        size_t produced = parser->nodeCount - nodeCount;

        DBCGLSLASTNode* funcCall = dbc_glslParserPopChildrenToNewNode(parser, produced);
        funcCall->type = DBC_GLSL_AST_FUNC_CALL;

        return ERR_SUCCESS;
    }

    return ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseFunctionCallHeaderNoParameters(DBCGLSLParser* parser) {
    DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

    if (dbc_strequal(tok->spelling, "void")) {
        parser->index++;
        return ERR_SUCCESS;
    }
    
    if (tok->type == DBC_GLSL_TOKEN_RPAREN) {
        return ERR_SUCCESS;
    }

    return ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseFunctionCallHeaderWithParameters(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    size_t nodeStart = parser->nodeCount;
    bool matched = false;

    do {
        tryparse(dbc_glslTryParseAssignmentExpression) {
            DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

            if (tok->type == DBC_GLSL_TOKEN_COMMA) {
                parser->index++;
                matched = true;
            }
        }
        else {
            matched = false;
        }

    } while(matched);

    size_t nodesProduced = parser->nodeCount - nodeStart;

    DBCGLSLASTNode* args = dbc_glslParserPopChildrenToNewNode(parser, nodesProduced);
    args->type = DBC_GLSL_AST_ARGUMENT_LIST;

    return ERR_SUCCESS;
}

ErrorCode dbc_glslTryParseFunctionIdentifier(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    tryparse(dbc_glslTryParseTypeSpecifier) {
        return code;
    }

    tryparse(dbc_glslTryParsePostfixExpression) {
        return code;
    }

    return ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseUnaryOperator(DBCGLSLParser* parser) {
    DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

    if (tok->type == DBC_GLSL_TOKEN_PLUS) {
        parser->index++;

        DBCGLSLASTNode* node = dbc_glslParserNode(parser);
        node->type = DBC_GLSL_AST_UNARY_PLUS;
        return ERR_SUCCESS;
    }
    else if (tok->type == DBC_GLSL_TOKEN_MINUS) {
        parser->index++;

        DBCGLSLASTNode* node = dbc_glslParserNode(parser);
        node->type = DBC_GLSL_AST_UNARY_NEGATIVE;
        return ERR_SUCCESS;
    }
    else if (tok->type == DBC_GLSL_TOKEN_LNOT) {
        parser->index++;

        DBCGLSLASTNode* node = dbc_glslParserNode(parser);
        node->type = DBC_GLSL_AST_UNARY_LNOT;
        return ERR_SUCCESS;
    }
    else if (tok->type == DBC_GLSL_TOKEN_BNOT) {
        parser->index++;

        DBCGLSLASTNode* node = dbc_glslParserNode(parser);
        node->type = DBC_GLSL_AST_UNARY_BNOT;
        return ERR_SUCCESS;
    }
    else {
        return ERR_NO_MATCH;
    }
}

ErrorCode dbc_glslTryParseMultiplicativeExpression(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    bool matched, matchedAny = false;

    size_t startNodes = parser->nodeCount;

    tryparse(dbc_glslTryParseUnaryExpression) {
        matched = true;
        matchedAny = true;
    } 
    else {
        return code;
    }

    while (true) {
        matched = false;

        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);
        size_t saved = parser->index;

        if (tok->type == DBC_GLSL_TOKEN_MUL) {
            parser->index++;

            tryparse(dbc_glslTryParseUnaryExpression) {
                DBCGLSLASTNode* mul = dbc_glslParserPopChildrenToNewNode(parser, 2);
                mul->type = DBC_GLSL_AST_MUL;
            }
            else {
                DBC_GLSL_ERR("Looks like a multiplication expression, but not followed by a unary expression {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        else if (tok->type == DBC_GLSL_TOKEN_DIV) {
            parser->index++;

            tryparse(dbc_glslTryParseUnaryExpression) {
                DBCGLSLASTNode* div = dbc_glslParserPopChildrenToNewNode(parser, 2);
                div->type = DBC_GLSL_AST_DIV;
            }
            else {
                DBC_GLSL_ERR("Looks like a divide expression, but not followed by a unary expression {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        else if (tok->type == DBC_GLSL_TOKEN_MOD) {
            parser->index++;

            tryparse(dbc_glslTryParseUnaryExpression) {
                DBCGLSLASTNode* mod = dbc_glslParserPopChildrenToNewNode(parser, 2);
                mod->type = DBC_GLSL_AST_MOD;
            }
            else {
                DBC_GLSL_ERR("Looks like a modulus expression, but not followed by a unary expression {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        else {
            break;
        }
    } 

    return matchedAny ? ERR_SUCCESS : ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseShiftExpression(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    bool matched, matchedAny = false;

    size_t startNodes = parser->nodeCount;

    tryparse(dbc_glslTryParseAdditiveExpression) {
        matched = true;
        matchedAny = true;
    } 
    else {
        return code;
    }

    while (true) {
        matched = false;

        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);
        size_t saved = parser->index;

        if (tok->type == DBC_GLSL_TOKEN_LSHIFT) {
            parser->index++;

            tryparse(dbc_glslTryParseAdditiveExpression) {
                DBCGLSLASTNode* shift = dbc_glslParserPopChildrenToNewNode(parser, 2);
                shift->type = DBC_GLSL_AST_LSHIFT;
            }
            else {
                DBC_GLSL_ERR("Looks like a left shift expression, but not followed by an additive expression {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        if (tok->type == DBC_GLSL_TOKEN_RSHIFT) {
            parser->index++;

            tryparse(dbc_glslTryParseAdditiveExpression) {
                DBCGLSLASTNode* shift = dbc_glslParserPopChildrenToNewNode(parser, 2);
                shift->type = DBC_GLSL_AST_RSHIFT;
            }
            else {
                DBC_GLSL_ERR("Looks like a right shift expression, but not followed by an additive expression {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        else {
            break;
        }
    } 

    return matchedAny ? ERR_SUCCESS : ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseRelationalExpression(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    bool matched, matchedAny = false;

    size_t startNodes = parser->nodeCount;

    tryparse(dbc_glslTryParseShiftExpression) {
        matched = true;
        matchedAny = true;
    } 
    else {
        return code;
    }

    while (true) {
        matched = false;

        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);
        size_t saved = parser->index;

        if (tok->type == DBC_GLSL_TOKEN_LESS) {
            parser->index++;

            tryparse(dbc_glslTryParseShiftExpression) {
                DBCGLSLASTNode* op = dbc_glslParserPopChildrenToNewNode(parser, 2);
                op->type = DBC_GLSL_AST_LESS;
            }
            else {
                DBC_GLSL_ERR("Looks like a less expression, but not followed by an shift expression {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        if (tok->type == DBC_GLSL_TOKEN_LESS) {
            parser->index++;

            tryparse(dbc_glslTryParseShiftExpression) {
                DBCGLSLASTNode* op = dbc_glslParserPopChildrenToNewNode(parser, 2);
                op->type = DBC_GLSL_AST_LESS;
            }
            else {
                DBC_GLSL_ERR("Looks like a less expression, but not followed by an shift expression {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        else if (tok->type == DBC_GLSL_TOKEN_GREATER) {
            parser->index++;

            tryparse(dbc_glslTryParseShiftExpression) {
                DBCGLSLASTNode* op = dbc_glslParserPopChildrenToNewNode(parser, 2);
                op->type = DBC_GLSL_AST_GREATER;
            }
            else {
                DBC_GLSL_ERR("Looks like a greater expression, but not followed by an shift expression {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        else if (tok->type == DBC_GLSL_TOKEN_LEQUAL) {
            parser->index++;

            tryparse(dbc_glslTryParseShiftExpression) {
                DBCGLSLASTNode* op = dbc_glslParserPopChildrenToNewNode(parser, 2);
                op->type = DBC_GLSL_AST_LESS_EQUAL;
            }
            else {
                DBC_GLSL_ERR("Looks like a less or equal expression, but not followed by an shift expression {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        else if (tok->type == DBC_GLSL_TOKEN_GEQUAL) {
            parser->index++;

            tryparse(dbc_glslTryParseShiftExpression) {
                DBCGLSLASTNode* op = dbc_glslParserPopChildrenToNewNode(parser, 2);
                op->type = DBC_GLSL_AST_GREATER_EQUAL;
            }
            else {
                DBC_GLSL_ERR("Looks like a greater or equal expression, but not followed by an shift expression {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        else {
            break;
        }
    } 

    return matchedAny ? ERR_SUCCESS : ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseEqualityExpression(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    bool matched, matchedAny = false;

    size_t startNodes = parser->nodeCount;

    tryparse(dbc_glslTryParseRelationalExpression) {
        matched = true;
        matchedAny = true;
    } 
    else {
        return code;
    }

    while (true) {
        matched = false;

        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);
        size_t saved = parser->index;

        if (tok->type == DBC_GLSL_TOKEN_EQUAL) {
            parser->index++;

            tryparse(dbc_glslTryParseRelationalExpression) {
                DBCGLSLASTNode* op = dbc_glslParserPopChildrenToNewNode(parser, 2);
                op->type = DBC_GLSL_AST_EQUAL;
            }
            else {
                DBC_GLSL_ERR("Looks like an equality expression, but not followed by a relational expression {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        else if (tok->type == DBC_GLSL_TOKEN_NEQUAL) {
            parser->index++;

            tryparse(dbc_glslTryParseRelationalExpression) {
                DBCGLSLASTNode* op = dbc_glslParserPopChildrenToNewNode(parser, 2);
                op->type = DBC_GLSL_AST_NOT_EQUAL;
            }
            else {
                DBC_GLSL_ERR("Looks like an equality expression, but not followed by a relational expression {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        else {
            break;
        }
    } 

    return matchedAny ? ERR_SUCCESS : ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseAndExpression(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    bool matched, matchedAny = false;

    size_t startNodes = parser->nodeCount;

    tryparse(dbc_glslTryParseEqualityExpression) {
        matched = true;
        matchedAny = true;
    } 
    else {
        return code;
    }

    while (true) {
        matched = false;

        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);
        size_t saved = parser->index;

        if (tok->type == DBC_GLSL_TOKEN_BAND) {
            parser->index++;

            tryparse(dbc_glslTryParseEqualityExpression) {
                DBCGLSLASTNode* op = dbc_glslParserPopChildrenToNewNode(parser, 2);
                op->type = DBC_GLSL_AST_BAND;
            }
            else {
                DBC_GLSL_ERR("Looks like an and expression, but not followed by an equality expression {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        else {
            break;
        }
    } 

    return matchedAny ? ERR_SUCCESS : ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseExclusiveOrExpression(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    bool matched, matchedAny = false;

    size_t startNodes = parser->nodeCount;

    tryparse(dbc_glslTryParseAndExpression) {
        matched = true;
        matchedAny = true;
    } 
    else {
        return code;
    }

    while (true) {
        matched = false;

        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);
        size_t saved = parser->index;

        if (tok->type == DBC_GLSL_TOKEN_BXOR) {
            parser->index++;

            tryparse(dbc_glslTryParseAndExpression) {
                DBCGLSLASTNode* op = dbc_glslParserPopChildrenToNewNode(parser, 2);
                op->type = DBC_GLSL_AST_BXOR;
            }
            else {
                DBC_GLSL_ERR("Looks like a binary xor expression, but not followed by an and expression {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        else {
            break;
        }
    } 

    return matchedAny ? ERR_SUCCESS : ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseExclusiveXorExpression(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    bool matched, matchedAny = false;

    size_t startNodes = parser->nodeCount;

    tryparse(dbc_glslTryParseAndExpression) {
        matched = true;
        matchedAny = true;
    } 
    else {
        return code;
    }

    while (true) {
        matched = false;

        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);
        size_t saved = parser->index;

        if (tok->type == DBC_GLSL_TOKEN_BXOR) {
            parser->index++;

            tryparse(dbc_glslTryParseAndExpression) {
                DBCGLSLASTNode* op = dbc_glslParserPopChildrenToNewNode(parser, 2);
                op->type = DBC_GLSL_AST_BXOR;
            }
            else {
                DBC_GLSL_ERR("Looks like a binary xor expression, but not followed by an and expression {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        else {
            break;
        }
    } 

    return matchedAny ? ERR_SUCCESS : ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseInclusiveOrExpression(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    bool matched, matchedAny = false;

    size_t startNodes = parser->nodeCount;

    tryparse(dbc_glslTryParseExclusiveOrExpression) {
        matched = true;
        matchedAny = true;
    } 
    else {
        return code;
    }

    while (true) {
        matched = false;

        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);
        size_t saved = parser->index;

        if (tok->type == DBC_GLSL_TOKEN_BOR) {
            parser->index++;

            tryparse(dbc_glslTryParseExclusiveOrExpression) {
                DBCGLSLASTNode* op = dbc_glslParserPopChildrenToNewNode(parser, 2);
                op->type = DBC_GLSL_AST_BOR;
            }
            else {
                DBC_GLSL_ERR("Looks like a binary or expression, but not followed by an xor expression {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        else {
            break;
        }
    } 

    return matchedAny ? ERR_SUCCESS : ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseLogicalAndExpression(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    bool matched, matchedAny = false;

    size_t startNodes = parser->nodeCount;

    tryparse(dbc_glslTryParseInclusiveOrExpression) {
        matched = true;
        matchedAny = true;
    } 
    else {
        return code;
    }

    while (true) {
        matched = false;

        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);
        size_t saved = parser->index;

        if (tok->type == DBC_GLSL_TOKEN_LAND) {
            parser->index++;

            tryparse(dbc_glslTryParseInclusiveOrExpression) {
                DBCGLSLASTNode* op = dbc_glslParserPopChildrenToNewNode(parser, 2);
                op->type = DBC_GLSL_AST_LAND;
            }
            else {
                DBC_GLSL_ERR("Looks like a logical and expression, but not followed by a binary or expression {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        else {
            break;
        }
    } 

    return matchedAny ? ERR_SUCCESS : ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseLogicalXorExpression(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    bool matched, matchedAny = false;

    size_t startNodes = parser->nodeCount;

    tryparse(dbc_glslTryParseLogicalAndExpression) {
        matched = true;
        matchedAny = true;
    } 
    else {
        return code;
    }

    while (true) {
        matched = false;

        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);
        size_t saved = parser->index;

        if (tok->type == DBC_GLSL_TOKEN_LXOR) {
            parser->index++;

            tryparse(dbc_glslTryParseLogicalAndExpression) {
                DBCGLSLASTNode* op = dbc_glslParserPopChildrenToNewNode(parser, 2);
                op->type = DBC_GLSL_AST_LXOR;
            }
            else {
                DBC_GLSL_ERR("Looks like a logical xor expression, but not followed by a logical and expression {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        else {
            break;
        }
    } 

    return matchedAny ? ERR_SUCCESS : ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseLogicalOrExpression(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    bool matched, matchedAny = false;

    size_t startNodes = parser->nodeCount;

    tryparse(dbc_glslTryParseLogicalXorExpression) {
        matched = true;
        matchedAny = true;
    } 
    else {
        return code;
    }

    while (true) {
        matched = false;

        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);
        size_t saved = parser->index;

        if (tok->type == DBC_GLSL_TOKEN_LXOR) {
            parser->index++;

            tryparse(dbc_glslTryParseLogicalXorExpression) {
                DBCGLSLASTNode* op = dbc_glslParserPopChildrenToNewNode(parser, 2);
                op->type = DBC_GLSL_AST_LOR;
            }
            else {
                DBC_GLSL_ERR("Looks like a logical or expression, but not followed by a logical xor expression {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        else {
            break;
        }
    } 

    return matchedAny ? ERR_SUCCESS : ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseConditionalExpression(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    size_t startNodes = parser->nodeCount;

    tryparse(dbc_glslTryParseLogicalOrExpression) {} 
    else {
        return code;
    }

    DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);
    
    if (tok->type != DBC_GLSL_TOKEN_TERNARY) {
        return ERR_SUCCESS;
    }

    parser->index++;

    tryparse(dbc_glslTryParseExpression) {
        DBC_GLSL_ERR("Looks like a ternary expression, but not followed by an expression {size_t}:{size_t}", tok->line, tok->col);
        return ERR_PARSE_FAIL;
    }

    tok = dbc_glslParserPeekToken(parser, 0);

    if (tok->type != DBC_GLSL_TOKEN_COLON) {
        DBC_GLSL_ERR("Looks like a ternary expression, but not followed by a colon {size_t}:{size_t}", tok->line, tok->col);
        return ERR_PARSE_FAIL;
    }

    parser->index++;

    tryparse(dbc_glslTryParseAssignmentExpression) {
        DBC_GLSL_ERR("Looks like a ternary expression, but not followed by an assignment expression {size_t}:{size_t}", tok->line, tok->col);
        return ERR_PARSE_FAIL;
    }

    size_t produced = parser->nodeCount - startNodes;

    DBCGLSLASTNode* node = dbc_glslParserPopChildrenToNewNode(parser, produced);
    node->type = DBC_GLSL_AST_TERNARY;

    return ERR_SUCCESS;
}

ErrorCode dbc_glslTryParseAssigmentExpression(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    size_t startNodes = parser->nodeCount;

    tryparse(dbc_glslTryParseConditionalExpression) {
        return code;
    } 

    tryparse(dbc_glslTryParseUnaryExpression) {} else { return ERR_NO_MATCH; }

    DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

    bool flags[] = {
        tok->type == DBC_GLSL_TOKEN_ASSIGN,
        tok->type == DBC_GLSL_TOKEN_MUL_ASSIGN,
        tok->type == DBC_GLSL_TOKEN_DIV_ASSIGN,
        tok->type == DBC_GLSL_TOKEN_MOD_ASSIGN,
        tok->type == DBC_GLSL_TOKEN_PLUS_ASSIGN,
        tok->type == DBC_GLSL_TOKEN_LSHIFT_ASSIGN,
        tok->type == DBC_GLSL_TOKEN_RSHIFT_ASSIGN,
        tok->type == DBC_GLSL_TOKEN_BAND_ASSIGN,
        tok->type == DBC_GLSL_TOKEN_BXOR_ASSIGN,
        tok->type == DBC_GLSL_TOKEN_BOR_ASSIGN,
    };

    if (!dbc_anyBool(flags)) {
        DBC_GLSL_ERR("Looks like a type 2 assignment expression, but not a known operator type {size_t}:{size_t}", tok->line, tok->col);
        return ERR_PARSE_FAIL;
    }

    tryparse(dbc_glslTryParseAssignmentExpression) {
        DBC_GLSL_ERR("Looks like a type 2 assignment expression, but not followed by an assignment expression {size_t}:{size_t}", tok->line, tok->col);
        return ERR_PARSE_FAIL;
    }

    size_t produced = parser->nodeCount - startNodes;

    DBCGLSLASTNode* node = dbc_glslParserPopChildrenToNewNode(parser, produced);

    switch (tok->type) {
        case DBC_GLSL_TOKEN_ASSIGN: { node->type = DBC_GLSL_AST_ASSIGN; } break;
        case DBC_GLSL_TOKEN_MUL_ASSIGN: { node->type = DBC_GLSL_AST_MUL_ASSIGN; } break;
        case DBC_GLSL_TOKEN_DIV_ASSIGN: { node->type = DBC_GLSL_AST_DIV_ASSIGN; } break;
        case DBC_GLSL_TOKEN_MOD_ASSIGN: { node->type = DBC_GLSL_AST_MOD_ASSIGN; } break;
        case DBC_GLSL_TOKEN_PLUS_ASSIGN: { node->type = DBC_GLSL_AST_PLUS_ASSIGN; } break;
        case DBC_GLSL_TOKEN_LSHIFT_ASSIGN: { node->type = DBC_GLSL_AST_LSHIFT_ASSIGN; } break;
        case DBC_GLSL_TOKEN_RSHIFT_ASSIGN: { node->type = DBC_GLSL_AST_RSHIFT_ASSIGN; } break;
        case DBC_GLSL_TOKEN_BAND_ASSIGN: { node->type = DBC_GLSL_AST_BAND_ASSIGN; } break;
        case DBC_GLSL_TOKEN_BXOR_ASSIGN: { node->type = DBC_GLSL_AST_BXOR_ASSIGN; } break;
        case DBC_GLSL_TOKEN_BOR_ASSIGN: { node->type = DBC_GLSL_AST_BOR_ASSIGN; } break;
        default: DBC_ASSERT(false, "Invalid token type");
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_glslTryParseExpression(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    size_t start = parser->nodeCount;

    tryparse(dbc_glslTryParseAssigmentExpression) {} else { return code; }

    DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

    if (tok->type != DBC_GLSL_TOKEN_COMMA) {
        return ERR_SUCCESS; // Early return so that single expressions just stay single, instead of getting wrapped as a list
    }

    while (tok->type == DBC_GLSL_TOKEN_COMMA) {
        parser->index++;

        tryparse(dbc_glslTryParseAssigmentExpression) { }
        else {
            DBC_GLSL_ERR("Looks like an expression list, but the comma is not followed by an expression {size_t}:{size_t}", tok->line, tok->col);
            return ERR_PARSE_FAIL;
        }
    }

    size_t produced = parser->nodeCount - start;

    DBCGLSLASTNode* exprlist = dbc_glslParserPopChildrenToNewNode(parser, produced);
    exprlist->type = DBC_GLSL_AST_EXPRESSION_LIST;

    return ERR_SUCCESS;
}

ErrorCode dbc_glslTryParseConstantExpression(DBCGLSLParser* parser) {
    return dbc_glslTryParseConditionalExpression(parser);
}

/*
 * TODO: This probably won't produce correct nodes, it needs tested
*/
ErrorCode dbc_glslTryParseDeclaration(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    tryparse(dbc_glslTryParseDeclaration) {
        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

        if (tok->type != DBC_GLSL_TOKEN_SEMICOLON) {
            DBC_GLSL_ERR("Declaration not followed by a semicolon {size_t}:{size_t}", tok->line, tok->col);
            return ERR_PARSE_FAIL;
        }

        parser->index++;
        return ERR_SUCCESS;
    }

    tryparse(dbc_glslTryParseInitDeclaratorList) {
        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

        if (tok->type != DBC_GLSL_TOKEN_SEMICOLON) {
            DBC_GLSL_ERR("Declaration not followed by a semicolon {size_t}:{size_t}", tok->line, tok->col);
            return ERR_PARSE_FAIL;
        }

        parser->index++;
        return ERR_SUCCESS;
    }

    DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

    // TODO figure out what this token's text should be
    if (dbc_strequal(tok->spelling, "")) {

    }

    tryparse(dbc_glslTryParseTypeQualifier) {
        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

        if (tok->type == DBC_GLSL_TOKEN_IDENTIFIER) {
            parser->index++;

            tok = dbc_glslParserPeekToken(parser, 0);

            if (tok->type == DBC_GLSL_TOKEN_LSQUARE) {
                tryparse(dbc_glslTryParseStructDeclarationList) {
                    tok = dbc_glslParserPeekToken(parser, 0);

                    if (tok->type != DBC_GLSL_TOKEN_RSQUARE) {
                        DBC_GLSL_ERR("Array declaration without closing square bracket {size_t}:{size_t}", tok->line, tok->col);
                        return ERR_PARSE_FAIL;
                    }

                    parser->index++;

                    tok = dbc_glslParserPeekToken(parser, 0);

                    if (tok->type == DBC_GLSL_TOKEN_IDENTIFIER) {

                        tryparse(dbc_glslTryParseArraySpecifier) {
                            tok = dbc_glslParserPeekToken(parser, 0);

                            if (tok->type != DBC_GLSL_TOKEN_SEMICOLON) {
                                DBC_GLSL_ERR("Unterminated array declaration {size_t}:{size_t}", tok->line, tok->col);
                                return ERR_PARSE_FAIL;
                            }

                            return ERR_SUCCESS;
                        }
                        else {
                            tok = dbc_glslParserPeekToken(parser, 0);

                            if (tok->type != DBC_GLSL_TOKEN_SEMICOLON) {
                                DBC_GLSL_ERR("Unterminated array declaration {size_t}:{size_t}", tok->line, tok->col);
                                return ERR_PARSE_FAIL;
                            }

                            return ERR_SUCCESS;
                        }
                    }
                    else if (tok->type == DBC_GLSL_TOKEN_SEMICOLON) {
                        parser->index++;

                        return ERR_SUCCESS;
                    }
                    else {
                        DBC_GLSL_ERR("Unterminated array declaration {size_t}:{size_t}", tok->line, tok->col);
                        return ERR_PARSE_FAIL;
                    }
                }
                else {
                    DBCGLSLToken* maybeident = dbc_glslParserPeekToken(parser, 0);

                    if (tok->type == DBC_GLSL_TOKEN_IDENTIFIER) {
                        parser->index++;

                        tok = dbc_glslParserPeekToken(parser, 0);

                        if (tok->type != DBC_GLSL_TOKEN_SEMICOLON) {
                            DBC_GLSL_ERR("Unterminated declaration {size_t}:{size_t}", tok->line, tok->col);
                            return ERR_PARSE_FAIL;
                        }

                        parser->index++;

                        return ERR_SUCCESS;
                    }
                    else if (tok->type == DBC_GLSL_TOKEN_SEMICOLON) {
                        parser->index++;

                        return ERR_SUCCESS;
                    }
                    else {
                        DBC_GLSL_ERR("Unrecognized declaration {size_t}:{size_t}", tok->line, tok->col);
                        return ERR_PARSE_FAIL;
                    }
                }
            }
            else if (tok->type == DBC_GLSL_TOKEN_SEMICOLON) {
                parser->index++;

                return ERR_SUCCESS;
            }
            else {
                DBC_GLSL_ERR("Unterminated declaration {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }
        }
        else if (tok->type == DBC_GLSL_TOKEN_SEMICOLON) {
            parser->index++;

            return ERR_SUCCESS;
        }
        else {
            DBC_GLSL_ERR("Unrecognized declaration {size_t}:{size_t}", tok->line, tok->col);
            return ERR_PARSE_FAIL;
        }
    }

    return ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseIdentifierList(DBCGLSLParser* parser) {
    DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

    size_t produced = 0;

    while (tok->type == DBC_GLSL_TOKEN_IDENTIFIER) {
        DBCGLSLASTNode* identnode = dbc_glslParserNode(parser);
        identnode->type = DBC_GLSL_AST_IDENTIFER;
        identnode->as.identifier.token = tok;

        parser->index++;
        produced++;

        tok = dbc_glslParserPeekToken(parser, 0);
        if (tok->type == DBC_GLSL_TOKEN_COMMA) {
            parser->index++;
        }
        else {
            break;
        }
    }

    if (produced > 0) {
        DBCGLSLASTNode* list = dbc_glslParserPopChildrenToNewNode(parser, produced);
        list->type = DBC_GLSL_AST_IDENTIFER_LIST;
    }

    return produced > 0 ? ERR_SUCCESS : ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseFunctionPrototype(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    tryparse(dbc_glslTryParseFunctionDeclarator) {
        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

        if (tok->type != DBC_GLSL_TOKEN_RPAREN) {
            DBC_GLSL_ERR("Function prototype doesn't have terminating right paren {size_t}:{size_t}", tok->line, tok->col);
            return ERR_PARSE_FAIL;
        }

        parser->index++;
        return ERR_SUCCESS;
    }

    return ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseFunctionDeclarator(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    tryparse(dbc_glslTryParseFunctionHeader) {
        return code;
    }

    tryparse(dbc_glslTryParseFunctionHeaderWithParameters) {
        return code;
    }

    return ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseFunctionHeaderWithParameters(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    size_t parameters = 0;
    
    tryparse(dbc_glslTryParseFunctionHeader) {
        tryparse(dbc_glslTryParseParameterDeclaration) {
            parameters = 1;
        }
        else {
            DBC_GLSL_ERR("Looks like a function header, but parameter declaration didn't match");
            return ERR_PARSE_FAIL;
        }
    }
    else {
        return ERR_NO_MATCH;
    }

    DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

    while(tok->type == DBC_GLSL_TOKEN_COMMA) {
        tryparse(dbc_glslTryParseParameterDeclaration) {

        }
        else {
            break;
        }

        tok = dbc_glslParserPeekToken(parser, 0);
    }

    // TODO: build the function and parameter list nodes

    return ERR_SUCCESS;
}

ErrorCode dbc_glslTryParseFunctionHeader(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    size_t start = parser->index;

    tryparse(dbc_glslTryParseFullySpecifiedType) {} 
    else {
        return ERR_NO_MATCH;
    }

    DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);
    DBCGLSLToken* paren = dbc_glslParserPeekToken(parser, 1);

    if (tok->type != DBC_GLSL_TOKEN_IDENTIFIER || paren->type != DBC_GLSL_TOKEN_LPAREN) {
        parser->index = start;
        return ERR_NO_MATCH;
    }

    DBCGLSLASTNode* nameNode = dbc_glslParserNode(parser);
    nameNode->type = DBC_GLSL_AST_FUNCTION_NAME;
    nameNode->as.function_name.token = tok;

    parser->index += 2;

    return ERR_SUCCESS;
}


ErrorCode dbc_glslTryParseParameterDeclarator(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    size_t start = parser->index;
    size_t nodes = parser->nodeCount;

    tryparse(dbc_glslTryParseTypeSpecifier) {}
    else {
        return ERR_NO_MATCH;
    }

    DBC_ASSERT(parser->nodeCount == nodes + 1, "dbc_glslTryParseParameterDeclarator: Expected type specifier to produce a node");

    DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);
    
    if (tok->type != DBC_GLSL_TOKEN_IDENTIFIER) {
        parser->index = start;
        return ERR_NO_MATCH;
    }

    DBCGLSLASTNode* node = dbc_glslParserPopChildrenToNewNode(parser, 1);
    node->type = DBC_GLSL_AST_FUNCTION_PARAMETER;
    node->as.function_parameter.name = tok;

    tryparse(dbc_glslTryParseArraySpecifier) {
        // TODO: figure out how the array specifier gets attached to the parameter

        return ERR_SUCCESS;
    }
    else {
        return ERR_SUCCESS;
    }
}

ErrorCode dbc_glslTryParseParameterDeclaration(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    // TODO: handle type qualifiers

    tryparse(dbc_glslTryParseTypeQualifier) {
        tryparse(dbc_glslTryParseParameterDeclarator) {

        }

        tryparse(dbc_glslTryParseParameterTypeSpecifier) {

        }
    }

    tryparse(dbc_glslTryParseParameterDeclarator) {
        return ERR_SUCCESS;
    }

    tryparse(dbc_glslTryParseParameterTypeSpecifier) {
        return ERR_SUCCESS;
    }

    return ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseParameterTypeSpecifier(DBCGLSLParser* parser) {
    return dbc_glslTryParseTypeSpecifier(parser);
}

ErrorCode dbc_glslTryParseInitDeclaratorList(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    size_t produced = 0;
    DBCGLSLASTNode* firstDecl = NULL;

    do {
        size_t nodeCount = parser->nodeCount;

        tryparse(dbc_glslTryParseSingleDeclaration) {
            if (!firstDecl) { firstDecl = dbc_glslParserPeekNode(parser, 0); }
        }
        else {
            break;
        }

        DBC_ASSERT(parser->nodeCount == nodeCount + 1, "dbc_glslTryParseInitDeclaratorList: Expected single declaration to produce a node");
        produced++;

        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

        if (tok->type != DBC_GLSL_TOKEN_COMMA) { break; }

        parser->index++;

        // TODO: figure out how to structure this, declarations and their types, bubbling the type of of the first decl, etc
    } while(true);

    return produced > 0 ? ERR_SUCCESS : ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseSingleDeclaration(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    size_t nodeCount = parser->nodeCount;
    size_t index = parser->index;

    tryparse(dbc_glslTryParseFullySpecifiedType) {
        DBC_ASSERT(parser->nodeCount == nodeCount + 1, "dbc_glslTryParseSingleDeclaration: expected fully specified type node");
    }
    else {
        return ERR_NO_MATCH;
    }

    DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

    if (tok->type != DBC_GLSL_TOKEN_IDENTIFIER) {
        parser->nodeCount = nodeCount;
        parser->index = index;
        return ERR_NO_MATCH;
    }

    parser->index++;

    DBCGLSLASTNode* varIdent = dbc_glslParserNode(parser);
    varIdent->type = DBC_GLSL_AST_VAR_IDENTIFIER;

    DBCGLSLASTNode* varDecl = dbc_glslParserPopChildrenToNewNode(parser, 2);
    varDecl->type = DBC_GLSL_AST_VAR_DECLARATION;

    tryparse(dbc_glslTryParseArraySpecifier) { /* no op on match or non-match, just fills in top's dimesions field */}

    tok = dbc_glslParserPeekToken(parser, 0);

    if (tok->type != DBC_GLSL_TOKEN_ASSIGN) {
        return ERR_SUCCESS;
    }

    parser->index++;

    nodeCount = parser->nodeCount;
    tryparse(dbc_glslTryParseInitializer) {
        DBC_ASSERT(parser->nodeCount == nodeCount + 1, "dbc_glslTryParseSingleDeclaration: expected initializer node");

        DBCGLSLASTNode* initializer = dbc_glslParserPopNode(parser);
        return dbc_glslParserAppendNodeChildren(parser, varDecl, &initializer, 1);
    }
    else {
        DBC_GLSL_ERR("Variable array declaration is followed by an assignment, but no initializer list {size_t}:{size_t}", tok->line, tok->col);
        return ERR_PARSE_FAIL;
    }
}

ErrorCode dbc_glslTryParseFullySpecifiedType(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    size_t nodeCount = parser->nodeCount;

    tryparse(dbc_glslTryParseTypeQualifier) {
        DBC_ASSERT(parser->nodeCount > nodeCount, "dbc_glslTryParseFullySpecifiedType: Expected node(s) from TypeQualifier");
    } else {}

    nodeCount = parser->nodeCount;

    tryparse(dbc_glslTryParseTypeSpecifier) {
        DBC_ASSERT(parser->nodeCount > nodeCount, "dbc_glslTryParseFullySpecifiedType: Expected node(s) from TypeSpecifier");
        // TODO: fixup this tree
        return ERR_SUCCESS;
    }
    else {
        return ERR_NO_MATCH;
    }
}

ErrorCode dbc_glslTryParseInvariantQualifier(DBCGLSLParser* parser) {
    DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

    if (dbc_strequal(tok->spelling, "invariant")) {
        parser->index++;

        DBCGLSLASTNode* node = dbc_glslParserNode(parser);
        node->type = DBC_GLSL_AST_QUALIFIER_INVARIANT;

        return ERR_SUCCESS;
    }
    else {
        return ERR_NO_MATCH;
    }
}

ErrorCode dbc_glslTryParseInterpolationQualifier(DBCGLSLParser* parser) {
    DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

    if (
        dbc_strequal(tok->spelling, "smooth") ||
        dbc_strequal(tok->spelling, "flat") ||
        dbc_strequal(tok->spelling, "noperspective")
    ) {
        parser->index++;

        DBCGLSLASTNode* node = dbc_glslParserNode(parser);
        node->type = DBC_GLSL_AST_QUALIFIER_INTERPOLATION;
        node->as.qual_interp.token = tok;

        return ERR_SUCCESS;
    }
    else {
        return ERR_NO_MATCH;
    }
}

ErrorCode dbc_glslTryParseLayoutQualifier(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;
    size_t index = parser->index;
    size_t nodeCount = parser->nodeCount;

    DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

    if (dbc_strequal(tok->spelling, "layout")) {
        parser->index++;
        tok = dbc_glslParserPeekToken(parser, 0);

        if (tok->type != DBC_GLSL_TOKEN_LPAREN) {
            parser->index = index;
            return ERR_NO_MATCH; 
        }

        parser++;

        tryparse(dbc_glslTryParseLayoutQualifierIdList) {
            DBC_ASSERT(parser->nodeCount > nodeCount, "dbc_glslTryParseLayoutQualifier: Expected node(s) from LayoutQualifierIdList");

            tok = dbc_glslParserPeekToken(parser, 0);

            if (tok->type != DBC_GLSL_TOKEN_RPAREN) {
                DBC_GLSL_ERR("Layout qualifier statement not terminated with an rparen {size_t}:{size_t}", tok->line, tok->col);
                return ERR_PARSE_FAIL;
            }

            parser->index++;
        }
        else {
            DBC_GLSL_ERR("Looks like a layout qualifier, but the parens don't contain a qualifier id list {size_t}:{size_t}", tok->line, tok->col);
            return ERR_PARSE_FAIL;
        }


        DBCGLSLASTNode* node = dbc_glslParserNode(parser);
        node->type = DBC_GLSL_AST_QUALIFIER_INVARIANT;

        return ERR_SUCCESS;
    }
    else {
        return ERR_NO_MATCH;
    }
}

// TODO: Pickup here, at the next rule in the official grammar https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.4.60.pdf




























 



























#if 0

ErrorCode dbc_glslTryParseExpression(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    size_t node_start = parser->nodeCount;
    DBCGLSLToken* tok = NULL;

    do {
        tryparse(dbc_glslTryParseAssignmentExpression) {} else { break; }
        tok = dbc_glslParserPeekToken(parser, 0);
    } while(tok->type == DBC_GLSL_TOKEN_COMMA);

    size_t nodes_produced = parser->nodeCount - node_start;

    if (nodes_produced == 0) { return ERR_NO_MATCH; }

    DBCGLSLASTNode* node = dbc_glslParserPopChildrenToNewNode(parser, nodes_produced);
    node->type = DBC_GLSL_AST_EXPRESSION;

    return ERR_SUCCESS;
}

ErrorCode dbc_glslTryParseSingleDeclaration(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    do {
        
    } while(code == ERR_SUCCESS);
}

ErrorCode dbc_glslTryParseStructDeclarationList(DBCGLSLParser* parser) {
    // note, combine the struct, struct name, and struct name[] ones
}

ErrorCode dbc_glslTryParseInitDeclaratorList(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    DBCGLSLToken* tok = NULL;
    bool run = true;
    bool matched = false;

    do {
        tryparse(dbc_glslTryParseSingleDeclaration) { if (code == ERR_SUCCESS) { matched = true; } } else { return code; }

        tok = dbc_glslParserPeekToken(parser, 0);

        if (tok->type == DBC_GLSL_TOKEN_COMMA) {
            tok = dbc_glslParserPeekToken(parser, 1);

            if (tok->type == DBC_GLSL_TOKEN_IDENTIFIER) {
                parser->index += 2;

                // TODO: cover the array_specifier, array_specifier = initializer, and = initializer cases
            }
            else {
                run = false;
            }
        }
        else {
            run = false;
        }

    } while(run);

    return matched ? ERR_SUCCESS : ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseFunctionPrototype(DBCGLSLParser* parser) {
    return ERR_NOT_IMPLEMENTED;
}

ErrorCode dbc_glslTryParseDeclaration(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    tryparse(dbc_glslTryParseFunctionPrototype) {
        return code;
    }

    tryparse(dbc_glslTryParseInitDeclaratorList) {
        return code;
    }

    tryparse(dbc_glslTryParseStructDeclarationList) {
        return code;
    }

    // Note: still gotta do the type qualifier ones

    return ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseFunctionDef(DBCGLSLParser* parser) {
    return ERR_NOT_IMPLEMENTED;
}

ErrorCode dbc_glslTrypParseExternalDecl(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    tryparse(dbc_glslTryParseFunctionDef) {
        return code;
    }

    tryparse(dbc_glslTryParseDeclaration) {
        return code;
    }

    DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

    if (tok->type == DBC_GLSL_TOKEN_SEMICOLON) {
        // Empty declaration, no need to create nodes
        parser->index++;
        return ERR_SUCCESS;
    }
    
    return ERR_NO_MATCH;
}

ErrorCode dbc_glslTryParseTranslationUnit(DBCGLSLParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    do {
        DBCGLSLToken* tok = dbc_glslParserPeekToken(parser, 0);

        while(tok->type == DBC_GLSL_TOKEN_COMMENT || tok->type == DBC_GLSL_TOKEN_DIRECTIVE) {
            parser->index ++;
            tok = dbc_glslParserPeekToken(parser, 0);
        }

        tryparse(dbc_glslTrypParseExternalDecl) { /* no op, continue */}
    } while(code == ERR_SUCCESS);

    return code;
}
#endif

ErrorCode dbc_glslParserInit(DBCGLSLParser* parser, DBCGLSLCompiler* compiler) {
    parser->compiler = compiler;
    parser->a = (DBCAllocator*)&compiler->arena;

    memset(parser, 0, sizeof(*parser));

    return ERR_SUCCESS;
}


ErrorCode dbc_glslCompilerInit(DBCGLSLCompiler* compiler) {
    ErrorCode code = ERR_SUCCESS;

    memset(compiler, 0, sizeof(*compiler));

    try(dbc_arenaAllocatorInit(&compiler->arena)) {
        return code;
    }

    try(dbc_glslLexerInit(&compiler->lexer, compiler)) {
        dbc_allocatorDeinit((DBCAllocator*)&compiler->arena);
        return code;
    }

    try (dbc_glslParserInit(&compiler->parser, compiler)) {
        dbc_glslLexerDeinit(&compiler->lexer);
        dbc_allocatorDeinit((DBCAllocator*)&compiler->arena);
        return code;
    }

    return code;
}

void dbc_glslCompilerDeinit(DBCGLSLCompiler* compiler) {
    dbc_glslLexerDeinit(&compiler->lexer);
}

DBCOptGLSLTokenArray dbc_glslCompilerLexStream(DBCGLSLCompiler* compiler, DBCOptStream* stream) {
    return dbc_glslLexerLexStream(&compiler->lexer, stream);
}

DBCOptGLSLTokenArray dbc_glslCompilerLexText(DBCGLSLCompiler* compiler, strview text) {
    return dbc_glslLexerLexText(&compiler->lexer, text);
}