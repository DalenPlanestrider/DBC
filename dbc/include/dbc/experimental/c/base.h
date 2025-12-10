#ifndef DBC_CBASE_H
#define DBC_CBASE_H

#include "dbc/core/string.h"
#include "dbc/core/allocator.h"
#include "dbc/container/array.h"

#define DBC_C_MAX_MACRO_ARGS 32

typedef struct DBCCLexerConfig {
    bool omitComments;      // If true, the lexer won't output any comment tokens
    bool omitWhitespace;    // If true, the lexer will only emit strictly necessary whitespace
    bool omitDocs;          // If true, any doc comments will be processed as regular block comments
} DBCCLexerConfig;

typedef struct DBCCPreproConfig {
    bool keepComments;          // If true, the preprocessor won't strip comments. Implies keepDocComments.
    bool keepDocComments;       // If true, the preprocessor won't strip doc comments
    bool includesAsComments;    // If true, instead of processing includes, it emits a comment where the include would have gone
    uint32_t maxStackDepth;     // Max expansion stack depth. Default: 256
} DBCCPreproConfig;

typedef struct DBCCParserConfig {
    int garbage;
} DBCCParserConfig;


typedef struct DBCCContext {
    DBCAllocator* alloc; // The general allocator to use for intermediary data. Default: dbc_globalAllocator()
    DBCAllocator* outputAllocator; // The allocator to store tokens and nodes in. Must be arena resettable. Default: created with the compiler

    bool givePartialTokens; // On error, give the partial output stream. Default: false

    DBCCLexerConfig lexer;
    DBCCPreproConfig preprocessor;
    DBCCParserConfig parser;
} DBCCContext;

typedef enum DBCCErrorStage {
    DBC_CERR_NONE,
    DBC_CERR_LEX,
    DBC_CERR_PRE,
    DBC_CERR_PARSE,
} DBCCErrorStage;

struct DBCCToken;
typedef struct DBCCToken DBCCToken;

typedef struct DBCCError {
    DBCCErrorStage stage;
    DBCCToken* token;
    size_t pos;
    size_t line;
    size_t col;
    strview file;
    str* message;
} DBCCError;


struct DBCCCompiler;
typedef struct DBCCCompiler DBCCCompiler;


#endif //DBC_CBASE_H
