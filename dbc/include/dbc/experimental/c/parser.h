#ifndef DBC_PARSER_H
#define DBC_PARSER_H

#include "dbc/experimental/c/base.h"
#include "dbc/experimental/c/token.h"
#include "dbc/system/arch.h"

struct DBCCParser;
typedef struct DBCCParser DBCCParser;

struct DBCCASTNode;
typedef struct DBCCASTNode DBCCASTNode;

//#define DBC_C_MAX_PRODUCTION_RULES 512
//typedef void (*DBCCProductionRule)(DBCCParser* parser);
//extern DBCCProductionRule rules[DBC_C_MAX_PRODUCTION_RULES];



typedef enum {
    DBC_CAST_NONE = 0,
    DBC_CAST_TRANSLATION_UNIT,
    DBC_CAST_FUNCTION_DECL,

    DBC_CAST_STORAGE_SPEC,
    DBC_CAST_TYPE_QUAL,
    DBC_CAST_TYPE_NUM_MOD,

    DBC_CAST_TYPE,
    DBC_CAST_POINTER,
    DBC_CAST_BLOCK,
    DBC_CAST_PARAMETER,
    DBC_CAST_PARAMLIST,
    DBC_CAST_IDENTIFIER,
    DBC_CAST_VARARG,
    DBC_CAST_PARAM_DECL,

    DBC_CAST_UNKNOWN_DECL,
    DBC_CAST_TYPEDEF_DECL,
    DBC_CAST_VAR_DECL,
    DBC_CAST_FUNC_DECL,
    DBC_CAST_STRUCT_DECL,
    DBC_CAST_STRUCT_FIELD_LIST,
    DBC_CAST_STRUCT_FIELD,

    DBC_CAST_ATTRIB_LIST,
    DBC_CAST_ATTRIB,
} DBCCASTNodeType;

bool dbc_castNodeIsDeclKind(DBCCASTNodeType type);
const char* dbc_castNodeTypeName(DBCCASTNodeType type);

typedef enum {
    DBC_CAST_FLAG_NONE          = 0x00000000,
    // Type qualifiers
    DBC_CAST_FLAG_CONST         = 0x00000001,
    DBC_CAST_FLAG_RESTRICT      = 0x00000002,
    DBC_CAST_FLAG_VOLATILE      = 0x00000004,
    DBC_CAST_FLAG_ATOMIC        = 0x00000008,
    // Storage specifiers
    DBC_CAST_FLAG_AUTO          = 0x00000010,
    DBC_CAST_FLAG_EXTERN        = 0x00000020,
    DBC_CAST_FLAG_REGISTER      = 0x00000040,
    DBC_CAST_FLAG_STATIC        = 0x00000080,
    DBC_CAST_FLAG_CONSTEXPR     = 0x00000100,
    DBC_CAST_FLAG_THREAD_LOCAL  = 0x00000200,
    // Function Specifiers
    DBC_CAST_FLAG_INLINE        = 0x00000400,
    DBC_CAST_FLAG_NORETURN      = 0x00000800,
    // Misc
    DBC_CAST_FLAG_ARRAY         = 0x00001000,
    DBC_CAST_FLAG_VARARG        = 0x00002000,
} DBCCASTNodeFlags;

typedef enum {
    DBC_CTYPE_FLAG_NONE         = 0x00000000,
    DBC_CTYPE_FLAG_SIGNED       = 0x00000001,
    DBC_CTYPE_FLAG_UNSIGNED     = 0x00000002,
    DBC_CTYPE_FLAG_SHORT        = 0x00000004,
    DBC_CTYPE_FLAG_LONG         = 0x00000008,
    DBC_CTYPE_FLAG_LONG_LONG    = 0x00000010,
    DBC_CTYPE_FLAG_COMPLEX      = 0x00000020,
    DBC_CTYPE_FLAG_IMAGINARY    = 0x00000040,

    DBC_CTYPE_FLAG_BASETYPE     = 0x00000080, // A base primitive, unmodified
    DBC_CTYPE_FLAG_EXTTYPE      = 0x00000100, // A modified primitive, like unsigned int
} DBCCTypeFlags;

static inline bool dbc_ctypeIsCompGen(DBCCTypeFlags flags) {
    return (flags & DBC_CTYPE_FLAG_BASETYPE) || (flags & DBC_CTYPE_FLAG_EXTTYPE);
}

static inline DBCCTypeFlags dbc_ctypeNumericComp(DBCCTypeFlags flags) {
    return flags & 0x7F;
}

struct DBCCASTNode {
    DBCCASTNodeType type;
    DBCCASTNodeFlags flags;

    DBCCASTNode* children;
    size_t childCount;

    struct {
        DBCCToken* doccomment;
    } metadata;

    union {
        struct { uint64_t val; } unum;
        struct { int64_t val; } inum;
        struct { DBCCToken* identifier; } identifier;
        struct {
            uint64_t typeno;
            str* displayName; // optional, check before use
        } type;
        struct { DBCCTypeFlags flags; } typeflags;
    } data;
};

DBC_OPTDECL(CASTNode,
    DBCCError error;
    DBCCASTNode* value;
);

typedef enum {
    DBC_CTYPE_NONE,
    DBC_CTYPE_PRIMITIVE,
    DBC_CTYPE_ENUM,
    DBC_CTYPE_TYPEDEF,
    DBC_CTYPE_STRUCT,
} DBCCTypeKind;


typedef struct {
    str* name;
    int64_t value;
} DBCCEnumValue;

struct DBCCStructFieldInfo;
typedef struct DBCCStructFieldInfo DBCCStructFieldInfo;

struct DBCCStructFieldInfo {
    str* name;
    uint64_t typeno;

    DBCCStructFieldInfo* fields;
    size_t fieldCount, fieldCap;
};

typedef struct {
    DBCCTypeKind kind;
    DBCCTypeFlags flags;

    str* name;
    size_t width;
    size_t alignment;

    union {
        struct {
            DBCCEnumValue* values;
            size_t valCout, valCap;
        } enumeration;
        struct {
            DBCCStructFieldInfo* fields;
            size_t fieldCount, fieldCap;
        } structure;
        struct {
            DBCCASTNode* type;
        } typedefinition;
    } as;

} DBCCTypeInfo;

typedef struct DBCCParsingCheckpoint {
    size_t pos;
    size_t nodeCount;
    uint32_t produced;
    bool matched;
} DBCCParsingCheckpoint;

typedef struct DBCCTokenParseSource {
    DBCCTokenSource base;
    DBCCTokenSource* original;
    bool skipWhitespace;
} DBCCTokenParseSource;

ErrorCode __dbc_ctokParseSrcAdvance(void* self, size_t amount, DBCCTokenArray* tokensOut);
void __dbc_ctokParseSrcDiscard(void* self, size_t amount);
DBCCToken* __dbc_ctokParseSrcPeek(void* self, ssize_t dist);

#define dbc_ctokenParseSourceInit(source) (DBCCTokenParseSource){ \
    .original = source, \
    .skipWhitespace = true, \
    .base = { \
        .advance = __dbc_ctokParseSrcAdvance, \
        .discard = __dbc_ctokParseSrcDiscard, \
        .peek = __dbc_ctokParseSrcPeek, \
    } \
}

struct DBCCParser {
    DBCAllocator* a;
    DBCAllocator* outputAlloc;
    DBCCCompiler* compiler;
    ErrorCode code;

    struct {
        bool partialOutput;
    } config;

    DBCCToken* doccomment;
    DBCJmpBuf jmpbuf;
    DBCCTokenStream srcStream;
    DBCCTokenParseSource srcAPI;
    DBCCTokenSource* input;
    uint32_t ruleid;

    DBCCTypeInfo* types;
    size_t typeCount, typeCap;

    bool matched;
    uint32_t produced;

    struct {
        uint32_t functionSpec;   // inline/noreturn
        uint32_t typeModifiers;  // long/short/unsigned/etc
    } state;

    DBCCASTNode* nodes;
    size_t nodeCount, nodeCap;

    DBCCParsingCheckpoint* checkpoints;
    size_t chkCount, chkCap;
};

void dbc_castPrint(DBCCCompiler* compiler, DBCCASTNode* node);
bool dbc_castEqual(DBCCASTNode* ast1, DBCCASTNode* ast2, DBCCASTNode** nullable mismatchOut);

#define dbc_cparIsErr(parser) ((parser)->code && (parser)->code != ERR_NO_MATCH)

ssize_t dbc_cparMakeNode(DBCCParser* parser, DBCCASTNodeType type);
DBCCTypeInfo* dbc_cparMakeType(DBCCParser* parser, strview name);
ErrorCode dbc_cparPopChildren(DBCCParser* parser, size_t count, DBCCASTNode* parent);
ErrorCode dbc_cparSpliceChildren(DBCCParser* parser, size_t start, size_t count, DBCCASTNode* parent);
void dbc_cparSwapNodes(DBCCParser* parser, size_t first, size_t second);
ErrorCode dbc_cparErr(DBCCParser* parser, ErrorCode code, const char* msg, ...);
void dbc_cparDiscardNodes(DBCCParser* parser, size_t count);

DBCCASTNode* dbc_cparPreceding(DBCCParser* parser, size_t amountBack);
DBCCASTNode* dbc_cparFirstOfType(DBCCParser* parser, DBCCASTNodeType type);
ssize_t dbc_cpareMakeDefaultType(DBCCParser* parser);
DBCCASTNode* dbc_cparPrevDecl(DBCCParser* parser);

DBCOptCASTNode dbc_cparParseTokens(DBCCParser* parser, const DBCCTokenArray* tokens);
ErrorCode dbc_cparInit(DBCCParser* parser, DBCCCompiler* comp, const DBCCContext* ctx);
void dbc_cparReset(DBCCParser* parser);
void dbc_cparDeinit(DBCCParser* parser);

ErrorCode dbc_cparCheckpoint(DBCCParser* parser);
void dbc_cparRollback(DBCCParser* parser);
void dbc_cparCheckDone(DBCCParser* parser);

DBCCASTNode* dbc_castDSL(DBCCCompiler* comp, DBCAllocator* a, ...);

#endif //DBC_PARSER_H