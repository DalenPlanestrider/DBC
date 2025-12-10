#ifndef DBC_CLEXER_H
#define DBC_CLEXER_H

#include "dbc/core/allocator.h"
#include "dbc/core/string.h"

#include "dbc/experimental/c/base.h"
#include "dbc/experimental/c/token.h"

typedef enum {
    DBC_CLEX_HALT = 0,
    DBC_CLEX_BEGIN,
    DBC_CLEX_STRINGLIT,
    DBC_CLEX_CHARLIT,
    DBC_CLEX_STRINGLIT_ESCAPE,
    DBC_CLEX_CHARLIT_ESCAPE,
    DBC_CLEX_IDENTIFIER,
    DBC_CLEX_DECNUM,
    DBC_CLEX_HEXNUM,
    DBC_CLEX_BINNUM,
    DBC_CLEX_OCTNUM,
    DBC_CLEX_INCLUDEPATH,
    DBC_CLEX_LINECOMMENT,
    DBC_CLEX_BLOCKCOMMENT,
} DBCCLexState;

const char* dbc_clexStateName(DBCCLexState state);

typedef struct {
    DBCAllocator* a;
    DBCOptStream* input;
    strbuf peekBuffer;
    size_t pos;
    size_t line, col;
} DBCCSourceStream;

ErrorCode dbc_csrcStreamInit(DBCCSourceStream* stream, DBCOptStream* input, size_t windowSize, DBCAllocator* a);
void dbc_csrcDeinit(DBCCSourceStream* stream);
char dbc_csrcPeek(DBCCSourceStream* src, ssize_t dist);
ErrorCode dbc_csrcDiscard(DBCCSourceStream* src, size_t count);
ErrorCode dbc_csrcAdvance(DBCCSourceStream* src, size_t count, strbuf* nullable out);

typedef struct {
    DBCAllocator* a;
    DBCCCompiler* compiler;

    DBCCLexerConfig config;
    DBCCSourceStream input;

    ErrorCode code;
    DBCCLexState state;
    bool tokenActive;
    strbuf tokenBuffer;
    size_t tokPos;
    size_t tokLine, tokCol;
    size_t loops;
    uint32_t metaState;

    uint32_t tokenFlags;

    DBCCError error;
    DBCCTokenArray output;
} DBCCLexer;

#ifdef DBC_INTERNAL
/** Create a lexer for lexing C source code
 * @param lexer The lexer to init
 * @param ctx (optional) The configuration, if any
 * @return ERR_ILLEGAL_PARAMS if lexer is NULL
 * @return ERR_SUCCESS otherwise
 */
ErrorCode dbc_clexerInit(DBCCLexer* lexer, DBCCCompiler* compiler, DBCCContext* nullable ctx);

/** Destroy any resources the lexer is holding. Will not clean up any output of the lexer */
void dbc_clexerDeinit(DBCCLexer* lexer);

/** Reset the lexer, preparing to lex a new input. Will not clean up any output of the lexer */
void dbc_clexerReset(DBCCLexer* lexer);


/** Lex a stream of text to an array of tokens
* @param lexer The lexer
* @param stream The text stream to read
*/
DBCOptCTokenArray dbc_clexStream(DBCCLexer* lexer, DBCOptStream* stream);
#endif

#endif //DBC_CLEXER_H
