#ifndef DBC_CPREPROCESSOR_H
#define DBC_CPREPROCESSOR_H

#include "dbc/experimental/c/base.h"
#include "dbc/experimental/c/token.h"
#include "dbc/experimental/c/lexer.h"

typedef enum {
    DBC_CPRE_HALT = 0,
    DBC_CPRE_BEGIN,
    DBC_CPRE_DIRECTIVE,
    DBC_CPRE_MACRODEF_IDENTIFIER,
    DBC_CPRE_MACRODEF_ARGS,
    DBC_CPRE_UNDEF_IDENTIFIER,
    DBC_CPRE_DEFBODY,
    DBC_CPRE_IFEXPR,
    DBC_CPRE_INCPATH,
    DBC_CPRE_SKIPWS,
    DBC_CPRE_CONDITION,
    DBC_CPRE_ELIF_CONDITION,
    DBC_CPRE_DEF_CONDITION,
    DBC_CPRE_NDEF_CONDITION,
    DBC_CPRE_DEF_ELIF_CONDITION,
    DBC_CPRE_NDEF_ELIF_CONDITION,
    DBC_CPRE_DROP,
    DBC_CPRE_EATLINE,
    DBC_CPRE_ERRMSG,
    DBC_CPRE_WARNMSG,
} DBCCPreproState;

/** Convert a perprocessor state enum value to a string
 * @param state The state to convert
 * @return The state as a string, or "Unknown" for unknown values
 */
const char* dbc_cpreStateName(DBCCPreproState state);




// ############################
// ## TOKEN STREAM AND INPUT ##
// ############################



struct DBCCTokenWeft {
    DBCCTokenSource base;
    DBCAllocator* a;
    DBCCTokenStream* streams;
    size_t count, cap;
};

ErrorCode __dbc_ctokWeftAdvance(void* weft, size_t amt, DBCCTokenArray* tokensOut);
void __dbc_ctokWeftDiscard(void* weft, size_t amt);
DBCCToken* __dbc_ctokWeftPeek(void* weft, ssize_t dist);
ErrorCode __dbc_ctokWeftExtend(void* weft, const DBCCTokenArray* tokens);
ErrorCode __dbc_ctokWeftInterleave(void* weft, DBCCTokenArray* tokens);

#define dbc_ctokWeftInit(alloc) (DBCCTokenWeft){ \
    .base = { \
        .advance = __dbc_ctokWeftAdvance, \
        .discard = __dbc_ctokWeftDiscard, \
        .peek = __dbc_ctokWeftPeek, \
        .extend = __dbc_ctokWeftExtend, \
        .interleave = __dbc_ctokWeftInterleave, \
        .zone = __dbc_ctoksrcZone, \
    }, \
    .a = (alloc) ? (alloc) : dbc_globalAllocator() \
}
void dbc_ctokWeftDeinit(DBCCTokenWeft* weft);
void dbc_ctokWeftClear(DBCCTokenWeft* weft);


// #################
// ## MACRO STUFF ##
// #################

typedef struct {
    DBCCToken* identifier;
    DBCCTokenArray body;
    DBCCTokenArray arguments;
    bool vararg;
    bool isParametric;
} DBCCMacro;


/** Destroy a macro */
void dbc_cmacroDeinit(DBCCMacro* macro);

typedef struct {
    DBCAllocator* a;
    DBCCMacro* macros;
    size_t count, cap;
} DBCCMacroArray;

#define dbc_cmacroArrInit(alloc) (DBCCMacroArray){ .a = (alloc) ? (alloc) : dbc_globalAllocator() }

/** Insert a macro in the macro array. Takes ownership of the macro.
 * @param arr The array to insert into
 * @param macro The macro to insert
 * @return ERR_ILLEGAL_PARAMS if either pointer is null
 * @return ERR_NO_ALLOCATOR if this is init of the array, but no allocator is available
 * @return ERR_ALLOC_FAIL if allocation failed
 * @return ERR_SUCCESS otherwise
 */
ErrorCode dbc_cmacroArrAppend(DBCCMacroArray* arr, DBCCMacro* macro);

/** Erase a macro from a macro array
 * @param arr The array to erase from
 * @param identifier The text of the identifier of the macro to erase
 */
void dbc_cmacroArrErase(DBCCMacroArray* arr, const char* identifier);

/** Retrive a macro by its identifier, or NULL
 * @param arr The array to search
 * @param identifier The identifier to searhch for
 * @return The pointer to the macro, or NULL if not found
 */
DBCCMacro* dbc_cmacroArrAt(DBCCMacroArray* arr, const char* identifier);

/** Destroy a macro array - clears it */
void dbc_cmacroArrDeinit(DBCCMacroArray* arr);

/** Empty a macro array - deletes all the macros inside */
void dbc_cmacroArrClear(DBCCMacroArray* arr);

/** Check if a macro is in the array */
bool dbc_cmacroArrContains(DBCCMacroArray* arr, const DBCCToken* identifier);

typedef struct {
    const DBCCToken* identifier;
    DBCCTokenStream initial;
    DBCCTokenStream final;
} DBCCMacroExpansion;

#define dbc_cmacroExpInit(ident, alloc) (DBCCMacroExpansion){ \
    .identifier = ident, \
    .initial = dbc_ctokenStreamInitInline(alloc), \
    .final = dbc_ctokenStreamInitInline(alloc) \
}

/** Destroy a macro expansion */
void dbc_cmacroExpDeinit(DBCCMacroExpansion* exp);

typedef struct {
    DBCAllocator* a;
    DBCCMacroExpansion* expansions;
    size_t count, cap;
} DBCCMacroExpansionArray;

#define dbc_cmacroExpArrInit(alloc) (DBCCMacroExpansionArray){ .a = (alloc) ? (alloc) : dbc_globalAllocator() }

ErrorCode dbc_cmacroExpArrPush(DBCCMacroExpansionArray* array, const DBCCToken* identifier, DBCCMacroExpansion** expOut);
void dbc_cmacroExpArrPop(DBCCMacroExpansionArray* array);
void dbc_cmacroExpArrDeinit(DBCCMacroExpansionArray* array);


typedef struct {
    bool active, any;
} DBCCPreproBranchState;

typedef struct {
    DBCAllocator* a;
    DBCCCompiler* compiler;

    DBCCPreproConfig config;

    DBCCLexer* lexer;
    DBCCTokenWeft weft;
    DBCCTokenSource* input;

    DBCCPreproState states[8];
    size_t stateCount;
    ErrorCode code;
    DBCCMacroArray macros;

    bool isParametricMacro;
    DBCCToken* macroIdentifier;
    DBCCTokenArray macroArgs;
    DBCCToken* curMacroArg;
    DBCCTokenArray macroBody;

    DBCCMacroExpansionArray expansion;

    DBCCTokenArray condition;
    DBCCPreproBranchState* branches;
    size_t branchCount, branchCap;
    size_t branchDepth;

    uint32_t parenDepth;
    size_t loops;

    DBCCError err;
    DBCCTokenArray output;
} DBCCPreprocessor;

ErrorCode dbc_cpreproInit(DBCCPreprocessor* preprocessor, DBCCCompiler* compiler, DBCCContext* nullable ctx);
void dbc_cpreproDeinit(DBCCPreprocessor* preprocessor);
void dbc_cpreproReset(DBCCPreprocessor* preprocessor);

DBCOptCTokenArray dbc_cpreproTokens(DBCCPreprocessor* preprocessor, const DBCCTokenArray* tokens);

void dbc_cprePrintCodePeek(DBCCPreprocessor* pre, DBCCTokenSource* input, uint32_t range, const char* nullable additionalMsg);
void dbc_cprePrintDefineTable(DBCCPreprocessor* preprocessor);

#endif //DBC_CPREPROCESSOR_H
