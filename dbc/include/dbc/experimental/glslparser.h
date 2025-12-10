#ifndef DBC_GLSL_PARSER_H
#define DBC_GLSL_PARSER_H

#include "dbc/core/string.h"

struct DBCGLSLCompiler;
typedef struct DBCGLSLCompiler DBCGLSLCompiler;

typedef enum DBCGLSLTokenType {
    DBC_GLSL_TOKEN_NONE,
    DBC_GLSL_TOKEN_IDENTIFIER,
    DBC_GLSL_TOKEN_DIRECTIVE,
    DBC_GLSL_TOKEN_COMMENT,
    DBC_GLSL_TOKEN_NUMBER,
    DBC_GLSL_TOKEN_LPAREN,
    DBC_GLSL_TOKEN_RPAREN,
    DBC_GLSL_TOKEN_LSQUARE,
    DBC_GLSL_TOKEN_RSQUARE,
    DBC_GLSL_TOKEN_LCURLY,
    DBC_GLSL_TOKEN_RCURLY,
    DBC_GLSL_TOKEN_DOT,
    DBC_GLSL_TOKEN_COMMA,
    DBC_GLSL_TOKEN_SEMICOLON,
    DBC_GLSL_TOKEN_COLON,
    DBC_GLSL_TOKEN_TERNARY,
    DBC_GLSL_TOKEN_INCREMENT,
    DBC_GLSL_TOKEN_DECREMENT,
    DBC_GLSL_TOKEN_PLUS,
    DBC_GLSL_TOKEN_MINUS,
    DBC_GLSL_TOKEN_DIV,
    DBC_GLSL_TOKEN_MUL,
    DBC_GLSL_TOKEN_MOD,
    DBC_GLSL_TOKEN_PLUS_ASSIGN,
    DBC_GLSL_TOKEN_MINUS_ASSIGN,
    DBC_GLSL_TOKEN_DIV_ASSIGN,
    DBC_GLSL_TOKEN_MUL_ASSIGN,
    DBC_GLSL_TOKEN_MOD_ASSIGN,
    DBC_GLSL_TOKEN_ASSIGN,
    DBC_GLSL_TOKEN_EQUAL,
    DBC_GLSL_TOKEN_NEQUAL,
    DBC_GLSL_TOKEN_GEQUAL,
    DBC_GLSL_TOKEN_LEQUAL,
    DBC_GLSL_TOKEN_LESS,
    DBC_GLSL_TOKEN_GREATER,
    DBC_GLSL_TOKEN_LNOT,
    DBC_GLSL_TOKEN_LAND,
    DBC_GLSL_TOKEN_LOR,
    DBC_GLSL_TOKEN_LXOR,
    DBC_GLSL_TOKEN_BNOT,
    DBC_GLSL_TOKEN_BAND,
    DBC_GLSL_TOKEN_BOR,
    DBC_GLSL_TOKEN_BXOR,
    DBC_GLSL_TOKEN_BNOT_ASSIGN,
    DBC_GLSL_TOKEN_BAND_ASSIGN,
    DBC_GLSL_TOKEN_BOR_ASSIGN,
    DBC_GLSL_TOKEN_BXOR_ASSIGN,
    DBC_GLSL_TOKEN_LSHIFT,
    DBC_GLSL_TOKEN_RSHIFT,
    DBC_GLSL_TOKEN_LSHIFT_ASSIGN,
    DBC_GLSL_TOKEN_RSHIFT_ASSIGN,
} DBCGLSLTokenType;

const char* dbc_glslTokenTypeName(DBCGLSLTokenType type);

typedef struct DBCGLSLToken {
    DBCGLSLTokenType type;
    str* spelling;
    size_t line, col;
} DBCGLSLToken;

typedef struct DBCGLSLTokenArray {
    DBCAllocator* a;
    DBCGLSLToken** tokens;
    size_t count, cap;
} DBCGLSLTokenArray;

DBC_OPTDECL(GLSLTokenArray, 
    DBCGLSLTokenArray tokens;
);

DBCOptGLSLTokenArray dbc_glslTokensClone(DBCGLSLTokenArray* array);
DBCOptGLSLTokenArray dbc_glslTokensSlice(DBCGLSLTokenArray* array, size_t start, size_t length);

typedef enum DBCGLSLLexState {
    DBC_GLSL_STATE_BEGIN,
    DBC_GLSL_STATE_HALT,
    DBC_GLSL_STATE_IDENTIFIER,
    DBC_GLSL_STATE_DIRECTIVE,
    DBC_GLSL_STATE_COMMENT,
    DBC_GLSL_STATE_NUMBER,
} DBCGLSLLexState;

typedef struct DBCGLSLLexer {
    DBCGLSLCompiler* compiler;
    DBCAllocator* alloc;
    strbuf tokenBuf;
    DBCGLSLLexState state;
    size_t line, col;
} DBCGLSLLexer;

typedef struct DBCGLSLType {
    DBCGLSLTokenArray tokens;
    size_t index;
} DBCGLSLType;

typedef enum DBCGLSLNodeType {
    DBC_GLSL_AST_NONE,
    DBC_GLSL_AST_VAR_IDENTIFIER,
    DBC_GLSL_AST_BOOL_LITERAL,
    DBC_GLSL_AST_FLOAT_LITERAL,
    DBC_GLSL_AST_DOUBLE_LITERAL,
    DBC_GLSL_AST_HALF_LITERAL,
    DBC_GLSL_AST_INT_LITERAL,
    DBC_GLSL_AST_UINT_LITERAL,
    DBC_GLSL_AST_ARRAY_ACCESS,
    DBC_GLSL_AST_EXPRESSION,
    DBC_GLSL_AST_FIELD_IDENTIFIER,
    DBC_GLSL_AST_FIELD_ACCESS,
    DBC_GLSL_AST_INCREMENT,
    DBC_GLSL_AST_DECREMENT,
    DBC_GLSL_AST_FUNC_CALL,
    DBC_GLSL_AST_ARGUMENT_LIST,
    DBC_GLSL_AST_UNARY_PLUS,
    DBC_GLSL_AST_UNARY_NEGATIVE,
    DBC_GLSL_AST_UNARY_LNOT,
    DBC_GLSL_AST_UNARY_BNOT,
    DBC_GLSL_AST_MUL,
    DBC_GLSL_AST_DIV,
    DBC_GLSL_AST_MOD,
    DBC_GLSL_AST_LSHIFT,
    DBC_GLSL_AST_RSHIFT,
    DBC_GLSL_AST_LESS,
    DBC_GLSL_AST_GREATER,
    DBC_GLSL_AST_LESS_EQUAL,
    DBC_GLSL_AST_GREATER_EQUAL,
    DBC_GLSL_AST_EQUAL,
    DBC_GLSL_AST_NOT_EQUAL,
    DBC_GLSL_AST_BAND,
    DBC_GLSL_AST_BXOR,
    DBC_GLSL_AST_BOR,
    DBC_GLSL_AST_LAND,
    DBC_GLSL_AST_LXOR,
    DBC_GLSL_AST_LOR,
    DBC_GLSL_AST_TERNARY,
    DBC_GLSL_AST_ASSIGN,
    DBC_GLSL_AST_MUL_ASSIGN,
    DBC_GLSL_AST_DIV_ASSIGN,
    DBC_GLSL_AST_MOD_ASSIGN,
    DBC_GLSL_AST_PLUS_ASSIGN,
    DBC_GLSL_AST_LSHIFT_ASSIGN,
    DBC_GLSL_AST_RSHIFT_ASSIGN,
    DBC_GLSL_AST_BAND_ASSIGN,
    DBC_GLSL_AST_BXOR_ASSIGN,
    DBC_GLSL_AST_BOR_ASSIGN,
    DBC_GLSL_AST_EXPRESSION_LIST,
    DBC_GLSL_AST_IDENTIFER,
    DBC_GLSL_AST_IDENTIFER_LIST,
    DBC_GLSL_AST_FUNCTION_NAME,
    DBC_GLSL_AST_FUNCTION_PARAMETER,
    DBC_GLSL_AST_VAR_DECLARATION,
    DBC_GLSL_AST_QUALIFIER_INVARIANT,
    DBC_GLSL_AST_QUALIFIER_INTERPOLATION,

    //DBC_GLSL_AST_PROGRAM,
    //DBC_GLSL_AST_FUNCTION_DECL,
    //DBC_GLSL_AST_FUNCTION_DEF,
    //DBC_GLSL_AST_INPUT_VAR,
    //DBC_GLSL_AST_UNIFORM_VAR,
} DBCGLSLNodeType;

struct DBCGLSLASTNode;
typedef struct DBCGLSLASTNode DBCGLSLASTNode;

struct DBCGLSLASTNode {
    DBCGLSLNodeType type;
    DBCGLSLASTNode** children;
    size_t childCount, childCap;

    union {
        struct { DBCGLSLToken* token; } identifier;
        struct { DBCGLSLToken* token; } var_identifier;
        struct { DBCGLSLToken* token; } field_identifer;
        struct { DBCGLSLToken* token; } function_name;
        struct { DBCGLSLToken* name; } function_parameter;
        struct { bool value; } bool_literal;
        struct { DBCGLSLToken* token; float value; } float_literal;
        struct { DBCGLSLToken* token; double value; } double_literal;
        struct { DBCGLSLToken* token; float value; } half_literal;
        struct { DBCGLSLToken* token; int64_t value; } int_literal;
        struct { DBCGLSLToken* token; uint64_t value; } uint_literal;
        struct {
            size_t* dimensions;
            size_t dimensionCount, dimensionCap;
        } var_declaration;
        struct { DBCGLSLToken* token; } qual_interp;
    } as;

};

typedef struct DBCGLSLParser {
    DBCGLSLCompiler* compiler;
    DBCAllocator* a;

    DBCGLSLType* types;
    size_t typeCount, typeCap;
    DBCGLSLTokenArray input;
    size_t index;

    DBCGLSLASTNode** nodeStack;
    size_t nodeCount, nodeCap;
} DBCGLSLParser;

struct DBCGLSLCompiler {
    DBCArena arena;
    DBCGLSLLexer lexer;
    DBCGLSLParser parser;
};

ErrorCode dbc_glslCompilerInit(DBCGLSLCompiler* compiler);
void dbc_glslCompilerDeinit(DBCGLSLCompiler* compiler);

DBCOptGLSLTokenArray dbc_glslCompilerLexStream(DBCGLSLCompiler* lexer, DBCOptStream* stream);
DBCOptGLSLTokenArray dbc_glslCompilerLexText(DBCGLSLCompiler* lexer, strview text);

#endif //DBC_GLSL_PARSER_H