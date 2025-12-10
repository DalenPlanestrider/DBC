#ifndef DBC_CTOKEN_H
#define DBC_CTOKEN_H

#include "dbc/core/allocator.h"
#include "dbc/core/string.h"

#include "dbc/experimental/c/base.h"

#define DBC_CTOKEN_DEBUG 1

#ifdef DBC_CTOKEN_DEBUG
#include "dbc/core/debug.h"
#define DBC_CTOKEN_TRACE_BUFFER_SIZE 16

// Actions:
// 0 - none
// 1 - create
// 2 - release
// 3 - refct

#endif

typedef enum DBCCTokenType {
    DBC_CTOK_NONE = 0,
    DBC_CTOK_SPACE,
    DBC_CTOK_TAB,
    DBC_CTOK_NEWLINE,
    DBC_CTOK_CONTINUEDLINE,
    DBC_CTOK_LINECOMMENT,
    DBC_CTOK_BLOCKCOMMENT,
    DBC_CTOK_DOCCOMMENT,
    DBC_CTOK_IDENTIFIER,
    DBC_CTOK_HASH,
    DBC_CTOK_INCLUDEPATH,
    DBC_CTOK_AMPERSAND,
    DBC_CTOK_ASTERISK,
    DBC_CTOK_COLON,
    DBC_CTOK_COMMA,
    DBC_CTOK_DOT,
    DBC_CTOK_SEMICOLON,
    DBC_CTOK_QUESTION,
    DBC_CTOK_ARROW,
    DBC_CTOK_STRINGLIT,
    DBC_CTOK_CHARLIT,
    DBC_CTOK_LPAREN,
    DBC_CTOK_RPAREN,
    DBC_CTOK_LCURLY,
    DBC_CTOK_RCURLY,
    DBC_CTOK_LSQUARE,
    DBC_CTOK_RSQUARE,
    DBC_CTOK_DECNUMBER,
    DBC_CTOK_PLUS,
    DBC_CTOK_MINUS,
    DBC_CTOK_DIV,
    DBC_CTOK_MOD,
    DBC_CTOK_PLUSASSIGN,
    DBC_CTOK_MINUSASSIGN,
    DBC_CTOK_MULASSIGN,
    DBC_CTOK_DIVASSIGN,
    DBC_CTOK_MODASSIGN,
    DBC_CTOK_INCREMENT,
    DBC_CTOK_DECREMENT,
    DBC_CTOK_LSHIFT,
    DBC_CTOK_RSHIFT,
    DBC_CTOK_LSHIFTASSIGN,
    DBC_CTOK_RSHIFTASSIGN,
    DBC_CTOK_LNOT,
    DBC_CTOK_LAND,
    DBC_CTOK_LOR,
    DBC_CTOK_BNOT,
    DBC_CTOK_BOR,
    DBC_CTOK_BXOR,
    DBC_CTOK_BANDASSIGN,
    DBC_CTOK_BORASSIGN,
    DBC_CTOK_BXORASSIGN,
    DBC_CTOK_BNOTASSIGN,
    DBC_CTOK_VARARG,
    DBC_CTOK_LEQUAL,
    DBC_CTOK_LESS,
    DBC_CTOK_GEQUAL,
    DBC_CTOK_GREATER,
    DBC_CTOK_NEQUAL,
    DBC_CTOK_EQUAL,
    DBC_CTOK_ASSIGN,
    DBC_CTOK_INVALID,
} DBCCTokenType;

typedef struct DBCCToken DBCCToken;

struct DBCCToken {
    DBCAllocator* a;

    DBCCToken* expandedFrom;
    str* content;
    size_t col;
    size_t line;
    DBCCTokenType type;
    uint16_t flags;
    uint32_t fileid;
};

const char* dbc_ctokenTypeName(DBCCTokenType type);

#define DBC_CTOK_FLAG_UNSIGNED 0x01
#define DBC_CTOK_FLAG_LONG 0x02
#define DBC_CTOK_FLAG_LONG_LONG 0x04
#define DBC_CTOK_FLAG_FLOAT 0x08

typedef struct DBCCTokenInfo {
    DBCCTokenType type;
    DBCCToken* expandedFrom;
    uint32_t flags;
    uint32_t fileid;
    size_t line;
    size_t col;
    strview content;
} DBCCTokenInfo;

/** Create a token from a pool.
* @param allocator The allocator to use. Must be arena-type resettable.
* @param info The token's info
* @return The created token, or NULL on alloc failure
*/
DBCCToken* dbc_ctokenCreate(DBCAllocator* allocator, const DBCCTokenInfo* info);

DBCCToken* dbc_ctokenDup(DBCCToken* token);

/** "DBC C Token Is Non Line Breaking White Space".
* @param tok Token
* @return tok.type in [[SPACE, TAB, CONTINUEDLINE]]
*/
bool dbc_ctokenIsNLBWS(const DBCCToken* tok);

/** Check if a token is whitespace
* @param tok Token
* @return tok.type in [[SPACE, TAB, CONTINUEDLINE, NEWLINE]]
*/
bool dbc_ctokenIsWhitespace(const DBCCToken* tok);

/** Check if a token is a comment or not.*/
bool dbc_ctokenIsComment(const DBCCToken* tok);

/** Immediately destroy a token and its contents. Probably
* not what you should be calling. You probably want Release.
* @param token The token to destroy
*/
void dbc_ctokenDeinit(DBCCToken* token);

/** Output a single token to the console for inspection.
* @param tok The token to print
*/
void dbc_ctokenPrint(const DBCCToken* tok);

//ErrorCode dbc_ctokenClone(DBCCToken* output, const DBCCToken* tok);

typedef struct {
    DBCAllocator* a;
    DBCCToken** tokens;
    size_t count, cap;
} DBCCTokenArray;


#define dbc_ctokensInitInline(alloc) { .a = (alloc) ? (alloc) : dbc_globalAllocator() }
#define dbc_ctokensInit(alloc) (DBCCTokenArray)dbc_ctokensInitInline(alloc)

/** Create space in a token list without filling it.
* @param array The array to reserve space in
* @param amt The number of tokens to reserve space for
* @return ERR_ILLEGAL_PARAMS if array is NULL or amt is zero
* @return ERR_ALLOC_FAIL if memory allocation failed
* @return ERR_NO_ALLOCATOR if the array doesn't have an allocator
* @return ERR_SUCCESS otherwise
*/
ErrorCode dbc_ctokensReserve(DBCCTokenArray* array, size_t amt);

/** Retrieve a token in the array, or a default one.
* @param array The array to check
* @param index The index to look at
* @return The token, or a default INVALID token if not found
*/
DBCCToken* dbc_ctokensAt(DBCCTokenArray* array, size_t index);

/** Destroy a token array and its contents.
* @param array The array to destroy
*/
void dbc_ctokensDeinit(DBCCTokenArray* array);

/** Destroy the contents of a token array, but leave it ready for insertion.
* @param array The array to clear
*/
void dbc_ctokensClear(DBCCTokenArray* array);

/** Duplicate a token array. Overwrites the dest array fully.
* @param dest The destination to duplicate the array to
* @param src The array to read from
* @return ERR_ILLEGAL_PARAMS if either array is NULL
* @return ERR_ALLOC_FAIL if memory allocation fails
* @return ERR_NO_ALLOCATOR if the array doesn't have an allocator
* @return ERR_SUCCESS otherwise
*/
ErrorCode dbc_ctokensCopy(DBCCTokenArray* dest, const DBCCTokenArray* src);

/** Append one token array onto the end of another
* @param dest The destination to append to
* @param src The array to read from
* @return ERR_ILLEGAL_PARAMS if either array is NULL
* @return ERR_ALLOC_FAIL if memory allocation fails
* @return ERR_NO_ALLOCATOR if the array doesn't have an allocator
* @return ERR_SUCCESS otherwise
*/
ErrorCode dbc_ctokensExtend(DBCCTokenArray* dest, const DBCCTokenArray* src);

/** Append a token to the end of a token array
*
* @param dest The destination to duplicate the array to
* @param src The array to read from
* @return ERR_ILLEGAL_PARAMS if either array is NULL
* @return ERR_ALLOC_FAIL if memory allocation fails
* @return ERR_NO_ALLOCATOR if the array doesn't have an allocator
* @return ERR_SUCCESS otherwise
*/
ErrorCode dbc_ctokensAppend(DBCCTokenArray* dest, DBCCToken* src);

/** Pop a token from the token list
* @param array The array to pop from
*/
void dbc_ctokensPop(DBCCTokenArray* array);

/** Print a token list for inspection.
* @param array The array of tokens to print
*/
void dbc_ctokensPrint(const DBCCTokenArray* array);

/** Serialize the text of a list of tokens to a stream.
* @param array The list of tokens to serialize
* @param stream The stream to write to
* @return ERR_ILLEGAL_PARAMS if array or stream is NULL
* @return ERR_OPT_INVALID if the stream is an invalid opt
* @return ERR_INVALID_STATE if the token list contains an invalid token
* @return (forwards the stream failure if write fails)
* @return ERR_SUCCESS otherwise
*/
ErrorCode dbc_ctokensSerialize(const DBCCTokenArray* array, DBCOptStream* stream);

/** Check if a particular token is present in the array, matching both contentn and type
* @param array The array to search
* @param token The token to search for
* @return true if found, false otherwise
*/
bool dbc_ctokensContains(const DBCCTokenArray* array, const DBCCToken* token);

/** Strips out all of the whitespaces in a token array, preserving all
* other tokens and their relative orders.
* @param tokens The token array to strip whitespace from
*/
void dbc_ctokensRemoveWhitespace(DBCCTokenArray* tokens);

DBC_OPTDECL(CTokenArray,
    DBCCError error;
    DBCCTokenArray value;
);


typedef struct DBCCTokenStream DBCCTokenStream;
typedef struct DBCCTokenWeft DBCCTokenWeft;
typedef struct DBCCTokenSource DBCCTokenSource;

struct DBCCTokenSource {
    /** Consume an amount of tokens, writing them to output */
    ErrorCode (*advance)(void* self, size_t amt, DBCCTokenArray* tokensOut);
    /** Consume an amount of tokens, discarding them */
    void (*discard)(void* self, size_t amt);
    /** Look at the token at offset from the current */
    DBCCToken* (*peek)(void* self, ssize_t offset);
    /** Append a token to the end of the current stream */
    ErrorCode (*append)(void* self, DBCCToken* token);
    /** Append multiple tokens to the end of the current stream */
    ErrorCode (*extend)(void* self, const DBCCTokenArray* tokens);
    /** Insert multiple tokens right after the current one */
    ErrorCode (*interleave)(void* self, DBCCTokenArray* tokens);
    /** Peek a whole surrounding zone of tokens */
    ErrorCode (*zone)(void* self, uint32_t range, DBCCTokenStream* tokensOut, ssize_t* centerOut);
};

ErrorCode __dbc_ctoksrcZone(void* self, uint32_t range, DBCCTokenStream* output, ssize_t* centerOut);

struct DBCCTokenStream {
    DBCCTokenSource base;
    DBCCTokenArray tokens;
    ssize_t pos;
};

ErrorCode __dbc_ctokStreamAdvance(void* stream, size_t amt, DBCCTokenArray* tokensOut);
void __dbc_ctokStreamDiscard(void* stream, size_t amt);
DBCCToken* __dbc_ctokStreamPeek(void* stream, ssize_t dist);
ErrorCode __dbc_ctokStreamAppend(void* stream, DBCCToken* token);
ErrorCode __dbc_ctokStreamExtend(void* stream, const DBCCTokenArray* tokens);

#define dbc_ctokenStreamInitInline(alloc) { \
    .base = { \
        .advance = __dbc_ctokStreamAdvance, \
        .discard = __dbc_ctokStreamDiscard, \
        .peek = __dbc_ctokStreamPeek, \
        .append = __dbc_ctokStreamAppend, \
        .extend = __dbc_ctokStreamExtend, \
        .zone = __dbc_ctoksrcZone, \
    }, \
    .tokens = dbc_ctokensInitInline(alloc), \
    .pos = 0 \
}

#define dbc_ctokenStreamInit(alloc) (DBCCTokenStream)dbc_ctokenStreamInitInline(alloc)
#define dbc_ctokenStreamDeinit(stream) dbc_ctokensDeinit(&((stream)->tokens)); memset((stream), 0, sizeof(DBCCTokenStream))



#endif //DBC_CTOKEN_H
