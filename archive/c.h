#ifndef DBC_LANGC_H
#define DBC_LANGC_H
#if 0
#include "dbc/core/allocator.h"
#include "dbc/core/string.h"

CPPGUARD

#define DBC_CMAXERR 256




















DBC_OPTDECL(CPreproResult,
    DBCCError error;
    DBCCTokenArray value;
);

/** Create a C preprocessor
 * @param preprocessor The preprocessor to initialize
 * @param lexer The (already init) lexer the preprocessor depends on
 * @param ctx (optional) Configuration, if any
 * @return ERR_ILLEGAL_PARAMS if preprocessor or lexer is NULL
 * @return ERR_SUCCESS otherwise
 */

DBCOptCPreproResult dbc_cpreproTokens(DBCCPreprocessor* preprocessor, const DBCCTokenArray* tokens);
DBCOptCPreproResult dbc_cpreproSource(DBCCPreprocessor* preprocessor, strview source);
DBCOptCPreproResult dbc_cpreproFile(DBCCPreprocessor* preprocessor, strview path);

typedef enum {
    DBC_CAST_NONE = 0,
} DBCCASTType;

typedef struct {
    DBCCASTType type;

    union {

    } as;
} DBCCASTNode;

typedef struct {
    DBCAllocator* a;
    DBCCPreprocessor* pre;
} DBCCParser;


DBC_OPTDECL(CASTNode,
    DBCCError error;
    DBCCASTNode* value;
);

ErrorCode dbc_cparserInit(DBCCParser* parser, DBCCPreprocessor* preprocessor);
void dbc_cparserDeinit(DBCCParser* parser);

DBCOptCASTNode dbc_cParseTokens(DBCCParser* parser, const DBCCTokenArray* tokens);
DBCOptCASTNode dbc_cParseSource(DBCCParser* parser, strview source);
DBCOptCASTNode dbc_cParseFile(DBCCParser* parser, strview path);



typedef struct {
    DBCCTokenPool pool;
    DBCCLexer lexer;
    DBCCPreprocessor preprocessor;
} DBCCCompiler;

ErrorCode dbc_ccompilerInit(DBCCCompiler* compiler, DBCCContext* nullable cx);
void dbc_ccompilerDeinit(DBCCCompiler* compiler);


CPPEND
#endif
#endif