#ifndef DBC_CCOMPILER_H
#define DBC_CCOMPILER_H

#include "dbc/experimental/c/token.h"
#include "dbc/experimental/c/lexer.h"
#include "dbc/experimental/c/preprocessor.h"
#include "dbc/experimental/c/parser.h"

struct DBCCCompiler {
    DBCAllocator* a;

    DBCArena tokenArena;
    DBCAllocator* outputAllocator;

    DBCCLexer lexer;
    DBCCPreprocessor prepro;
    DBCCParser parser;

    str** includePaths;
    size_t includeCount, includeCap;

    str** pathTable;
    size_t pathCount, pathCap;

    uint32_t* pathStack;
    size_t pathStackCount, pathStackCap;

    DBCCError* errors;
    size_t errCount, errCap;



    bool partialOutput;
};

ErrorCode dbc_ccompilerInit(DBCCCompiler* comp, DBCCContext* nullable ctx);
void dbc_ccompilerDeinit(DBCCCompiler* comp);

ErrorCode dbc_ccompilerAddIncludePath(DBCCCompiler* comp, strview path);

DBCOptCTokenArray dbc_ccompilerLexStream(DBCCCompiler* compiler, DBCOptStream* stream);
DBCOptCTokenArray dbc_ccompilerLexSource(DBCCCompiler* compiler, strview source);
DBCOptCTokenArray dbc_ccompilerLexFile(DBCCCompiler* compiler, strview path);

DBCOptCTokenArray dbc_ccompilerPreproStream(DBCCCompiler* compiler, DBCOptStream* stream);
DBCOptCTokenArray dbc_ccompilerPreproSource(DBCCCompiler* compiler, strview source);
DBCOptCTokenArray dbc_ccompilerPreproFile(DBCCCompiler* compiler, strview path);
DBCOptCTokenArray dbc_ccompilerPreproTokens(DBCCCompiler* compiler, const DBCCTokenArray* tokens);

DBCOptCASTNode dbc_ccompilerParseStream(DBCCCompiler* comp, DBCOptStream* stream);
DBCOptCASTNode dbc_ccompilerParseSource(DBCCCompiler* comp, strview source);
DBCOptCASTNode dbc_ccompilerParseFile(DBCCCompiler* comp, strview source);
DBCOptCASTNode dbc_ccompilerParseTokens(DBCCCompiler* comp, const DBCCTokenArray* tokens);
DBCOptCASTNode dbc_ccompilerParseText(DBCCCompiler* comp, strview text);

#ifdef DBC_INTERNAL
uint32_t __dbc_ccompilerCurrentPathID(DBCCCompiler* comp);
strview __dbc_ccompilerCurrentPath(DBCCCompiler* comp);
void __dbc_ccompilerClearPaths(DBCCCompiler* comp);
uint32_t __dbc_ccompilerPushPath(DBCCCompiler* comp, strview path);
strview __dbc_ccompilerPathFor(DBCCCompiler* comp, uint32_t id);
void __dbc_ccompilerPushIfFirst(DBCCCompiler* comp, strview path);
void __dbc_ccompilerClearPathsIfFirst(DBCCCompiler* comp);
DBCCError* __dbc_ccompilerMakeError(DBCCCompiler* comp, DBCCErrorStage stage, strview errmsg);
#endif

#endif //DBC_CCOMPILER_H
