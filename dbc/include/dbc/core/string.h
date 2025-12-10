#ifndef DBC_STRING_H
#define DBC_STRING_H

#include "dbc/core/core.h"
#include "dbc/core/allocator.h"
#include "dbc/core/stream.h"
#include "dbc/core/optionals.h"


typedef uint32_t DBCCodepoint;

#define DBC_STRFLAG_UNICODE         0x0000000000000001 // Unicode is present in the string
#define DBC_STRFLAG_LAZY_UNICODE    0x0000000000000002 // This needs checked if unicode is present - and ideally unset this flag and set that one
#define DBC_STRFLAG_UNICODE_NFC     0x0000000000000004
#define DBC_STRFLAG_UNICODE_NFD     0x0000000000000008

// An owned string
typedef struct DBCStr {
    DBCAllocator* allocator;
    size_t len;
    uint32_t flags;
    char data[];
} str;

// A view/slice of a string
typedef struct DBCStrview {
    const char* data;
    size_t len;
    uint32_t flags;
} strview;

// Essentially just a strview (pointer compatible, even),
// but carries additional data for tokenization
typedef struct DBCStrtoken {
    const char* data;
    size_t len;
    uint32_t flags;
    const char* start;
    size_t parentLen;
} strtoken;

// How a stack allocated strbuf should handle running out of space
typedef enum DBCStrbufOverflowPolicy {
    STRBUF_APPEND_PARTIAL,  // Append what we can, but still error (default)
    STRBUF_SILENT_DROP,     // Append what we can, treat as success
    STRBUF_ABORT,           // Do not append anything, error
} DBCStrbufOverflowPolicy;

// A mutable heap or stack allocated string buffer
typedef struct DBCStrbuf {
    DBCAllocator* allocator;
    char* data;
    size_t buflen, bufavail;
    DBCStrbufOverflowPolicy overflowPolicy;
    uint32_t flags;
} strbuf;




/* API design:
 * String Types:
 *  char* - can't avoid it
 *  str* - heap allocated owned string (exclusively pointer type)
 *  strview/strview* - non-owning view/slice (value type, passed by either)
 *  strbuf - heap or stack allocated mutable buffer (is value type, always passed by pointer)
 *
 * String Creation:
 *  str* strdup(DBCAllocator*, string string);
 *  strview strviewFrom(string string);
 *  strview strviewSlice(sting string, size_t start, size_t len);
 *  strbuf strbufInit(DBCAllocator*);
 *  strbuf strbufStack(size_t size);
 *  size_t strncpy(char* dest, string string, size_t max);
 *
 * String Info/Checking
 *  bool isUnicode(string str);
 *  size_t strlen(string string);
 *  bool strequal(string s1, string s2);
 *  bool strnequal(string s1, string s2, size_t n);
 *  bool strprefix(string string, string prefix);
 *  bool strsuffix(string string, string suffix);
 *  bool strcontains(string string, string needle);
 *
 *  ssize_t strfind(string string, string delimiter);
 *  ssize_t strfindNext(string, string, string delimiter, ssize_t prev);
 *
 *  strtoken strtok(string string, string delimiter);
 *  strtoken strtokNext(string string, string delimiter, strtoken* prev);
 *  strview strtokToView(strtoken);
 *
 * String Manipulation:
 *  ErrorCode strbufAppend(strbuf*, string/char);
 *  ErrorCode strbufInsert(strbuf*, string/char, size_t index);
 *  ErrorCode strbufPopBack(strbuf*, size_t amount);
 *  ErrorCode strbufPopFront(strbuf*, size_t amount);
 *  ErrorCode strbufErase(strbuf*, size_t index, size_t amount);
 *  void strbufTrimLeft(strbuf*);
 *  void strbufTrimRight(strbuf*);
 *  void strbufTrim(strbuf*);
 *  void strbufPadLeft(strbuf*, string/char padding, size_t len);
 *  void strbufPadRight(strubf* string/char padding, size_t len);
 *  void strbufClear(strbuf*);
 *  ErrorCode strbufReserve(strbuf*, size_t size);
 *  void strbufRoll(strbuf*, string/char);
 *  ErrorCode strbufReplace(strbuf*, string/char orig, string/char new);
 *  void strbufReverse(strbuf*);
 *
 *  void strviewPopBack(strview*, size_t amt);
 *  void strviewPopFront(strview*, size_t amt);
 *  void strviewTruncate(strview*, size_t length);
 *  ErrorCode strviewShift(strbuf*, strview*, size_t amt);
 *  ErrorCode strviewShiftUntil(strbuf*, strview*, string delimiter);
 *
 * Extra Utilities
 *  ErrorCode strbufFormat(strbuf*, const char* msg, ...);
 *  ErrorCode strbufFormatV(strbuf*, const char* msg, va_list args);
 *  -none yet-
 */



CPPGUARD

/** A memory compare. Intelligently uses SIMD if supported.
 * @param m1 Memory region 1
 * @param m2 Memory region 2
 * @param len The number of bytes to compare
 * @return -1 if m1 < m2, 1 if m1 > m2, 0 if m1 == m2
 */
int dbc_memcmp(const void* m1, const void* m2, size_t len);



//[[[STRNCPY]]]
size_t dbc_strncpyC(char* dest, const char* string, size_t len);
size_t dbc_strncpyStr(char* dest, const str* string, size_t len);
size_t dbc_strncpyStrbuf(char* dest, const strbuf* string, size_t len);
size_t dbc_strncpyStrviewPtr(char* dest, const strview* string, size_t len);
size_t dbc_strncpyStrview(char* dest, strview string, size_t len);
//[[[END]]]

//[[[STRDUP]]]
str* dbc_strdupC(DBCAllocator* nullable alloc, const char* str);
str* dbc_strdupStr(DBCAllocator* nullable alloc, const str* str);
str* dbc_strdupStrbuf(DBCAllocator* nullable alloc, const strbuf* str);
str* dbc_strdupStrviewPtr(DBCAllocator* nullable alloc, const strview* str);
str* dbc_strdupStrview(DBCAllocator* nullable alloc, strview str);
//[[[END]]]

//[[[STRVIEWFROM]]]
strview dbc_strviewFromC(const char* str);
strview dbc_strviewFromStr(const str* str);
strview dbc_strviewFromStrbuf(const strbuf* str);
strview dbc_strviewFromStrviewPtr(const strview* str);
strview dbc_strviewFromStrview(strview str);
//[[[END]]]

//[[[STRVIEWSLICE]]]
strview dbc_strviewSliceC(const char* str, size_t start, size_t len);
strview dbc_strviewSliceStr(const str* str, size_t start, size_t len);
strview dbc_strviewSliceStrbuf(const strbuf* str, size_t start, size_t len);
strview dbc_strviewSliceStrviewPtr(const strview* str, size_t start, size_t len);
strview dbc_strviewSliceStrview(strview str, size_t start, size_t len);
//[[[END]]]

#if DBC_COMPILER_MSVC
#define dbc_sv(text) (strview){ .data = text, .len = sizeof(text) - 1, .flags = DBC_STRFLAG_LAZY_UNICODE }
#define dbc_static_sv(text) { text, sizeof(text) - 1, DBC_STRFLAG_LAZY_UNICODE }
#else
/** Create a string view at compile time using a string literal */
#define dbc_sv(text) (strview){ .data = text, .len = sizeof(text) - 1, .flags = DBC_STRFLAG_LAZY_UNICODE }
#define dbc_static_sv(text) dbc_sv(text)
#endif


#ifndef __cplusplus
/** Create a fixed-size strbuf on the stack */
#define dbc_strbufStack(size) (strbuf){ \
    .allocator = NULL, \
    .buflen = size - 1, \
    .bufavail = size - 1, \
    .data = (char[size]){0}, \
    .overflowPolicy = STRBUF_APPEND_PARTIAL \
}
#endif

/** Create a heap allocated strbuf. Use dbc_strbufStack for a stack-allocated one */
strbuf dbc_strbufInit(DBCAllocator* nullable alloc);

/** Deinit a strbuf. Only works on heap allocated ones, but safe to call on stack allocated ones */
void dbc_strbufDeinit(strbuf* buf);



//[[[ISUNICODE]]]
bool dbc_isUnicodeC(const char* string);
bool dbc_isUnicodeStr(const str* string);
bool dbc_isUnicodeStrbuf(const strbuf* string);
bool dbc_isUnicodeStrviewPtr(const strview* string);
bool dbc_isUnicodeStrview(strview string);
//[[[END]]]

//[[[STRLEN]]]
size_t dbc_strlenC(const char* string);
size_t dbc_strlenStr(const str* string);
size_t dbc_strlenStrbuf(const strbuf* string);
size_t dbc_strlenStrviewPtr(const strview* string);
size_t dbc_strlenStrview(strview string);
//[[[END]]]

//[[[STREQUAL]]]
bool dbc_strequalCToC(const char* str1, const char* str2);
bool dbc_strequalCToStr(const char* str1, const str* str2);
bool dbc_strequalCToStrbuf(const char* str1, const strbuf* str2);
bool dbc_strequalCToStrviewPtr(const char* str1, const strview* str2);
bool dbc_strequalCToStrview(const char* str1, strview str2);
bool dbc_strequalStrToC(const str* str1, const char* str2);
bool dbc_strequalStrToStr(const str* str1, const str* str2);
bool dbc_strequalStrToStrbuf(const str* str1, const strbuf* str2);
bool dbc_strequalStrToStrviewPtr(const str* str1, const strview* str2);
bool dbc_strequalStrToStrview(const str* str1, strview str2);
bool dbc_strequalStrbufToC(const strbuf* str1, const char* str2);
bool dbc_strequalStrbufToStr(const strbuf* str1, const str* str2);
bool dbc_strequalStrbufToStrbuf(const strbuf* str1, const strbuf* str2);
bool dbc_strequalStrbufToStrviewPtr(const strbuf* str1, const strview* str2);
bool dbc_strequalStrbufToStrview(const strbuf* str1, strview str2);
bool dbc_strequalStrviewPtrToC(const strview* str1, const char* str2);
bool dbc_strequalStrviewPtrToStr(const strview* str1, const str* str2);
bool dbc_strequalStrviewPtrToStrbuf(const strview* str1, const strbuf* str2);
bool dbc_strequalStrviewPtrToStrviewPtr(const strview* str1, const strview* str2);
bool dbc_strequalStrviewPtrToStrview(const strview* str1, strview str2);
bool dbc_strequalStrviewToC(strview str1, const char* str2);
bool dbc_strequalStrviewToStr(strview str1, const str* str2);
bool dbc_strequalStrviewToStrbuf(strview str1, const strbuf* str2);
bool dbc_strequalStrviewToStrviewPtr(strview str1, const strview* str2);
bool dbc_strequalStrviewToStrview(strview str1, strview str2);
//[[[END]]]

//[[[STRNEQUAL]]]
bool dbc_strnequalCToC(const char* str1, const char* str2, size_t len);
bool dbc_strnequalCToStr(const char* str1, const str* str2, size_t len);
bool dbc_strnequalCToStrbuf(const char* str1, const strbuf* str2, size_t len);
bool dbc_strnequalCToStrviewPtr(const char* str1, const strview* str2, size_t len);
bool dbc_strnequalCToStrview(const char* str1, strview str2, size_t len);
bool dbc_strnequalStrToC(const str* str1, const char* str2, size_t len);
bool dbc_strnequalStrToStr(const str* str1, const str* str2, size_t len);
bool dbc_strnequalStrToStrbuf(const str* str1, const strbuf* str2, size_t len);
bool dbc_strnequalStrToStrviewPtr(const str* str1, const strview* str2, size_t len);
bool dbc_strnequalStrToStrview(const str* str1, strview str2, size_t len);
bool dbc_strnequalStrbufToC(const strbuf* str1, const char* str2, size_t len);
bool dbc_strnequalStrbufToStr(const strbuf* str1, const str* str2, size_t len);
bool dbc_strnequalStrbufToStrbuf(const strbuf* str1, const strbuf* str2, size_t len);
bool dbc_strnequalStrbufToStrviewPtr(const strbuf* str1, const strview* str2, size_t len);
bool dbc_strnequalStrbufToStrview(const strbuf* str1, strview str2, size_t len);
bool dbc_strnequalStrviewPtrToC(const strview* str1, const char* str2, size_t len);
bool dbc_strnequalStrviewPtrToStr(const strview* str1, const str* str2, size_t len);
bool dbc_strnequalStrviewPtrToStrbuf(const strview* str1, const strbuf* str2, size_t len);
bool dbc_strnequalStrviewPtrToStrviewPtr(const strview* str1, const strview* str2, size_t len);
bool dbc_strnequalStrviewPtrToStrview(const strview* str1, strview str2, size_t len);
bool dbc_strnequalStrviewToC(strview str1, const char* str2, size_t len);
bool dbc_strnequalStrviewToStr(strview str1, const str* str2, size_t len);
bool dbc_strnequalStrviewToStrbuf(strview str1, const strbuf* str2, size_t len);
bool dbc_strnequalStrviewToStrviewPtr(strview str1, const strview* str2, size_t len);
bool dbc_strnequalStrviewToStrview(strview str1, strview str2, size_t len);
//[[[END]]]

//[[[STRPREFIX]]]
bool dbc_strprefixCToC(const char* string, const char* prefix);
bool dbc_strprefixCToStr(const char* string, const str* prefix);
bool dbc_strprefixCToStrbuf(const char* string, const strbuf* prefix);
bool dbc_strprefixCToStrviewPtr(const char* string, const strview* prefix);
bool dbc_strprefixCToStrview(const char* string, strview prefix);
bool dbc_strprefixStrToC(const str* string, const char* prefix);
bool dbc_strprefixStrToStr(const str* string, const str* prefix);
bool dbc_strprefixStrToStrbuf(const str* string, const strbuf* prefix);
bool dbc_strprefixStrToStrviewPtr(const str* string, const strview* prefix);
bool dbc_strprefixStrToStrview(const str* string, strview prefix);
bool dbc_strprefixStrbufToC(const strbuf* string, const char* prefix);
bool dbc_strprefixStrbufToStr(const strbuf* string, const str* prefix);
bool dbc_strprefixStrbufToStrbuf(const strbuf* string, const strbuf* prefix);
bool dbc_strprefixStrbufToStrviewPtr(const strbuf* string, const strview* prefix);
bool dbc_strprefixStrbufToStrview(const strbuf* string, strview prefix);
bool dbc_strprefixStrviewPtrToC(const strview* string, const char* prefix);
bool dbc_strprefixStrviewPtrToStr(const strview* string, const str* prefix);
bool dbc_strprefixStrviewPtrToStrbuf(const strview* string, const strbuf* prefix);
bool dbc_strprefixStrviewPtrToStrviewPtr(const strview* string, const strview* prefix);
bool dbc_strprefixStrviewPtrToStrview(const strview* string, strview prefix);
bool dbc_strprefixStrviewToC(strview string, const char* prefix);
bool dbc_strprefixStrviewToStr(strview string, const str* prefix);
bool dbc_strprefixStrviewToStrbuf(strview string, const strbuf* prefix);
bool dbc_strprefixStrviewToStrviewPtr(strview string, const strview* prefix);
bool dbc_strprefixStrviewToStrview(strview string, strview prefix);
//[[[END]]]

//[[[STRSUFFIX]]]
bool dbc_strsuffixCToC(const char* string, const char* suffix);
bool dbc_strsuffixCToStr(const char* string, const str* suffix);
bool dbc_strsuffixCToStrbuf(const char* string, const strbuf* suffix);
bool dbc_strsuffixCToStrviewPtr(const char* string, const strview* suffix);
bool dbc_strsuffixCToStrview(const char* string, strview suffix);
bool dbc_strsuffixStrToC(const str* string, const char* suffix);
bool dbc_strsuffixStrToStr(const str* string, const str* suffix);
bool dbc_strsuffixStrToStrbuf(const str* string, const strbuf* suffix);
bool dbc_strsuffixStrToStrviewPtr(const str* string, const strview* suffix);
bool dbc_strsuffixStrToStrview(const str* string, strview suffix);
bool dbc_strsuffixStrbufToC(const strbuf* string, const char* suffix);
bool dbc_strsuffixStrbufToStr(const strbuf* string, const str* suffix);
bool dbc_strsuffixStrbufToStrbuf(const strbuf* string, const strbuf* suffix);
bool dbc_strsuffixStrbufToStrviewPtr(const strbuf* string, const strview* suffix);
bool dbc_strsuffixStrbufToStrview(const strbuf* string, strview suffix);
bool dbc_strsuffixStrviewPtrToC(const strview* string, const char* suffix);
bool dbc_strsuffixStrviewPtrToStr(const strview* string, const str* suffix);
bool dbc_strsuffixStrviewPtrToStrbuf(const strview* string, const strbuf* suffix);
bool dbc_strsuffixStrviewPtrToStrviewPtr(const strview* string, const strview* suffix);
bool dbc_strsuffixStrviewPtrToStrview(const strview* string, strview suffix);
bool dbc_strsuffixStrviewToC(strview string, const char* suffix);
bool dbc_strsuffixStrviewToStr(strview string, const str* suffix);
bool dbc_strsuffixStrviewToStrbuf(strview string, const strbuf* suffix);
bool dbc_strsuffixStrviewToStrviewPtr(strview string, const strview* suffix);
bool dbc_strsuffixStrviewToStrview(strview string, strview suffix);
//[[[END]]]

//[[[STRCONTAINS]]]
bool dbc_strcontainsCToC(const char* string, const char* needle);
bool dbc_strcontainsCToStr(const char* string, const str* needle);
bool dbc_strcontainsCToStrbuf(const char* string, const strbuf* needle);
bool dbc_strcontainsCToStrviewPtr(const char* string, const strview* needle);
bool dbc_strcontainsCToStrview(const char* string, strview needle);
bool dbc_strcontainsStrToC(const str* string, const char* needle);
bool dbc_strcontainsStrToStr(const str* string, const str* needle);
bool dbc_strcontainsStrToStrbuf(const str* string, const strbuf* needle);
bool dbc_strcontainsStrToStrviewPtr(const str* string, const strview* needle);
bool dbc_strcontainsStrToStrview(const str* string, strview needle);
bool dbc_strcontainsStrbufToC(const strbuf* string, const char* needle);
bool dbc_strcontainsStrbufToStr(const strbuf* string, const str* needle);
bool dbc_strcontainsStrbufToStrbuf(const strbuf* string, const strbuf* needle);
bool dbc_strcontainsStrbufToStrviewPtr(const strbuf* string, const strview* needle);
bool dbc_strcontainsStrbufToStrview(const strbuf* string, strview needle);
bool dbc_strcontainsStrviewPtrToC(const strview* string, const char* needle);
bool dbc_strcontainsStrviewPtrToStr(const strview* string, const str* needle);
bool dbc_strcontainsStrviewPtrToStrbuf(const strview* string, const strbuf* needle);
bool dbc_strcontainsStrviewPtrToStrviewPtr(const strview* string, const strview* needle);
bool dbc_strcontainsStrviewPtrToStrview(const strview* string, strview needle);
bool dbc_strcontainsStrviewToC(strview string, const char* needle);
bool dbc_strcontainsStrviewToStr(strview string, const str* needle);
bool dbc_strcontainsStrviewToStrbuf(strview string, const strbuf* needle);
bool dbc_strcontainsStrviewToStrviewPtr(strview string, const strview* needle);
bool dbc_strcontainsStrviewToStrview(strview string, strview needle);
//[[[END]]]

//[[[STRFIND]]]
ssize_t dbc_strfindCToC(const char* string, const char* needle);
ssize_t dbc_strfindCToStr(const char* string, const str* needle);
ssize_t dbc_strfindCToStrbuf(const char* string, const strbuf* needle);
ssize_t dbc_strfindCToStrviewPtr(const char* string, const strview* needle);
ssize_t dbc_strfindCToStrview(const char* string, strview needle);
ssize_t dbc_strfindStrToC(const str* string, const char* needle);
ssize_t dbc_strfindStrToStr(const str* string, const str* needle);
ssize_t dbc_strfindStrToStrbuf(const str* string, const strbuf* needle);
ssize_t dbc_strfindStrToStrviewPtr(const str* string, const strview* needle);
ssize_t dbc_strfindStrToStrview(const str* string, strview needle);
ssize_t dbc_strfindStrbufToC(const strbuf* string, const char* needle);
ssize_t dbc_strfindStrbufToStr(const strbuf* string, const str* needle);
ssize_t dbc_strfindStrbufToStrbuf(const strbuf* string, const strbuf* needle);
ssize_t dbc_strfindStrbufToStrviewPtr(const strbuf* string, const strview* needle);
ssize_t dbc_strfindStrbufToStrview(const strbuf* string, strview needle);
ssize_t dbc_strfindStrviewPtrToC(const strview* string, const char* needle);
ssize_t dbc_strfindStrviewPtrToStr(const strview* string, const str* needle);
ssize_t dbc_strfindStrviewPtrToStrbuf(const strview* string, const strbuf* needle);
ssize_t dbc_strfindStrviewPtrToStrviewPtr(const strview* string, const strview* needle);
ssize_t dbc_strfindStrviewPtrToStrview(const strview* string, strview needle);
ssize_t dbc_strfindStrviewToC(strview string, const char* needle);
ssize_t dbc_strfindStrviewToStr(strview string, const str* needle);
ssize_t dbc_strfindStrviewToStrbuf(strview string, const strbuf* needle);
ssize_t dbc_strfindStrviewToStrviewPtr(strview string, const strview* needle);
ssize_t dbc_strfindStrviewToStrview(strview string, strview needle);
//[[[END]]]

//[[[STRFINDNEXT]]]
ssize_t dbc_strfindNextCToC(const char* string, const char* needle, ssize_t prev);
ssize_t dbc_strfindNextCToStr(const char* string, const str* needle, ssize_t prev);
ssize_t dbc_strfindNextCToStrbuf(const char* string, const strbuf* needle, ssize_t prev);
ssize_t dbc_strfindNextCToStrviewPtr(const char* string, const strview* needle, ssize_t prev);
ssize_t dbc_strfindNextCToStrview(const char* string, strview needle, ssize_t prev);
ssize_t dbc_strfindNextStrToC(const str* string, const char* needle, ssize_t prev);
ssize_t dbc_strfindNextStrToStr(const str* string, const str* needle, ssize_t prev);
ssize_t dbc_strfindNextStrToStrbuf(const str* string, const strbuf* needle, ssize_t prev);
ssize_t dbc_strfindNextStrToStrviewPtr(const str* string, const strview* needle, ssize_t prev);
ssize_t dbc_strfindNextStrToStrview(const str* string, strview needle, ssize_t prev);
ssize_t dbc_strfindNextStrbufToC(const strbuf* string, const char* needle, ssize_t prev);
ssize_t dbc_strfindNextStrbufToStr(const strbuf* string, const str* needle, ssize_t prev);
ssize_t dbc_strfindNextStrbufToStrbuf(const strbuf* string, const strbuf* needle, ssize_t prev);
ssize_t dbc_strfindNextStrbufToStrviewPtr(const strbuf* string, const strview* needle, ssize_t prev);
ssize_t dbc_strfindNextStrbufToStrview(const strbuf* string, strview needle, ssize_t prev);
ssize_t dbc_strfindNextStrviewPtrToC(const strview* string, const char* needle, ssize_t prev);
ssize_t dbc_strfindNextStrviewPtrToStr(const strview* string, const str* needle, ssize_t prev);
ssize_t dbc_strfindNextStrviewPtrToStrbuf(const strview* string, const strbuf* needle, ssize_t prev);
ssize_t dbc_strfindNextStrviewPtrToStrviewPtr(const strview* string, const strview* needle, ssize_t prev);
ssize_t dbc_strfindNextStrviewPtrToStrview(const strview* string, strview needle, ssize_t prev);
ssize_t dbc_strfindNextStrviewToC(strview string, const char* needle, ssize_t prev);
ssize_t dbc_strfindNextStrviewToStr(strview string, const str* needle, ssize_t prev);
ssize_t dbc_strfindNextStrviewToStrbuf(strview string, const strbuf* needle, ssize_t prev);
ssize_t dbc_strfindNextStrviewToStrviewPtr(strview string, const strview* needle, ssize_t prev);
ssize_t dbc_strfindNextStrviewToStrview(strview string, strview needle, ssize_t prev);
//[[[END]]]

//[[[STRTOK]]]
strtoken dbc_strtokCToC(const char* string, const char* delimiter);
strtoken dbc_strtokCToStr(const char* string, const str* delimiter);
strtoken dbc_strtokCToStrbuf(const char* string, const strbuf* delimiter);
strtoken dbc_strtokCToStrviewPtr(const char* string, const strview* delimiter);
strtoken dbc_strtokCToStrview(const char* string, strview delimiter);
strtoken dbc_strtokStrToC(const str* string, const char* delimiter);
strtoken dbc_strtokStrToStr(const str* string, const str* delimiter);
strtoken dbc_strtokStrToStrbuf(const str* string, const strbuf* delimiter);
strtoken dbc_strtokStrToStrviewPtr(const str* string, const strview* delimiter);
strtoken dbc_strtokStrToStrview(const str* string, strview delimiter);
strtoken dbc_strtokStrbufToC(const strbuf* string, const char* delimiter);
strtoken dbc_strtokStrbufToStr(const strbuf* string, const str* delimiter);
strtoken dbc_strtokStrbufToStrbuf(const strbuf* string, const strbuf* delimiter);
strtoken dbc_strtokStrbufToStrviewPtr(const strbuf* string, const strview* delimiter);
strtoken dbc_strtokStrbufToStrview(const strbuf* string, strview delimiter);
strtoken dbc_strtokStrviewPtrToC(const strview* string, const char* delimiter);
strtoken dbc_strtokStrviewPtrToStr(const strview* string, const str* delimiter);
strtoken dbc_strtokStrviewPtrToStrbuf(const strview* string, const strbuf* delimiter);
strtoken dbc_strtokStrviewPtrToStrviewPtr(const strview* string, const strview* delimiter);
strtoken dbc_strtokStrviewPtrToStrview(const strview* string, strview delimiter);
strtoken dbc_strtokStrviewToC(strview string, const char* delimiter);
strtoken dbc_strtokStrviewToStr(strview string, const str* delimiter);
strtoken dbc_strtokStrviewToStrbuf(strview string, const strbuf* delimiter);
strtoken dbc_strtokStrviewToStrviewPtr(strview string, const strview* delimiter);
strtoken dbc_strtokStrviewToStrview(strview string, strview delimiter);
//[[[END]]]

//[[[STRTOKNEXT]]]
strtoken dbc_strtokNextC(const char* delimiter, const strtoken* prev);
strtoken dbc_strtokNextStr(const str* delimiter, const strtoken* prev);
strtoken dbc_strtokNextStrbuf(const strbuf* delimiter, const strtoken* prev);
strtoken dbc_strtokNextStrviewPtr(const strview* delimiter, const strtoken* prev);
strtoken dbc_strtokNextStrview(strview delimiter, const strtoken* prev);
//[[[END]]]

#define dbc_strtokToView(token) (strview){ .data = (token).data, .len = (token).len, .flags = (token).flags }







/** Check if a character is ASCII whitespace */
bool dbc_isWhitespace(char character);

/** Check if a character is an ASCII number */
bool dbc_isNumber(char character);

/** Check if a character is an ASCII alphabetical character */
bool dbc_isAlpha(char character);

/** Escape an unprintable character to its printable format. If
 * not a known character like \t, it just copies the input character
 * to the output.
 *
 * @param chara The character to escape
 * @param output The buffer the output will be writen to
 * @return The number of bytes written to the output
 */
size_t dbc_escapeUnprintable(char chara, char output[8]);

/** Convert a hexadecimal digit into its numeric value
 * @param digit The hex digit, '0' - '9', 'A' or 'a' - 'F' or 'f'
 * @return 0 - 15
 */
uint8_t dbc_hexDigitValue(char digit);

/** Check if a strview is empty */
bool dbc_strviewEmpty(strview view);

/** Pop a single char off the end of a strview. NULL and empty view safe.
 * @param view The view to pop from. NULL safe.
 * @return The popped char, or '\0' for NULL or empty views
 */
char dbc_strviewPopChar(strview* view);

/** Equivalent to popping chars in a loop.
 * @param view The view to pop from. NULL safe.
 * @param count The number of chars to pop
 */
void dbc_strviewPopChars(strview* view, size_t count);

/** Pop a UTF-8 encoded codepoint from a strview.
 * @param view The view to pop from. NULL safe.
 * @return The popped codepoint
 */
DBCCodepoint dbc_strviewPopCodepoint(strview* view);

/** Pop until the beginning of the strview is a given delimiter, or all characters are exhausted.
* @param view The view to pop from. NULL safe.
* @param delim The delimiter to search form
* @return A strview containing all popped chars
*/
strview dbc_strviewPopUntilChar(strview* view, char delim);

/** Advance the beginning of a strview
 * @param view The view to advance. NULL safe.
 * @return The previous beginning, or '\0' for NULL or empty views
 */
char dbc_strviewAdvanceChar(strview* view);

void dbc_strviewAdvanceBy(strview* view, size_t amount);

/** Advance a strview all the way to the end, causing it to be length 0.
 * @param view The view to advance
 */
void dbc_strviewAdvanceToEnd(strview* view);

/** Shift characters from a strview into a strbuf until a delimiter is reached, or all characters are exhausted.
 * Returns without modification to any parameters if any parameter is NULL.
 * @param view The view to shift from. NULL safe.
 * @param buf The buffer to shift into. NULL safe.
 * @param delim The delimiter to search for. NULL safe.
*/
void dbc_strviewShiftUntil(strview* view, strbuf* buf, const char* delim);

/** Check if a substring occurs anywhere in a strview
 * @param view The view to check. NULL safe
 * @param needle The substring to search for. NULL safe.
 * @return True if present, false if not present or any parameters are NULL.
 */
bool dbc_strviewContains(strview* view, const char* needle);

/** Truncate a strview, so that it is len bytes long or less
* @param view The view to truncate. NULL safe
* @param len The length to truncate to
*/
void dbc_strviewTruncate(strview* view, size_t len);


typedef struct DBCOptNumberParse {
    bool valid;
    ErrorCode code;
    DBCNumberType type;
    size_t errorLoc;

    union {
        int8_t i8;
        int16_t i16;
        int32_t i32;
        int64_t i64;
        uint8_t u8;
        uint16_t u16;
        uint32_t u32;
        uint64_t u64;
        float f32;
        double f64;
    } value;
} DBCOptNumberParse;

DBCOptNumberParse dbc_strToU64(strview string);
DBCOptNumberParse dbc_strToI64(strview string);
DBCOptNumberParse dbc_strToFloat(strview string);
DBCOptNumberParse dbc_strToDouble(strview string);






/** Reserve space in a strbuf. Only works on heap allocated ones */
ErrorCode dbc_strbufReserve(strbuf* buf, size_t bytes);

/** Empty the contents of the strbuf without releasing memory */
void dbc_strbufClear(strbuf* buf);

/** Insert a str* into a strbuf */
void dbc_strbufInsertStr(strbuf* buf, size_t index, str* string);
/** Instert a strview into a strbuf */
void dbc_strbufInsertStrview(strbuf* buf, size_t index, strview string);
/** Insert a C-string into a strbuf */
void dbc_strbufInsertCstr(strbuf* buf, size_t index, const char* string);

/** Append a str at the end of a strbuf */
ErrorCode dbc_strbufAppendStrPtr(strbuf* buf, str* string);
/** Append a strview at the end of a strbuf */
ErrorCode dbc_strbufAppendStrview(strbuf* buf, strview string);
/** Append a strview* at the end of a strbuf */
ErrorCode dbc_strbufAppendStrviewPtr(strbuf* buf, const strview* string);
/** Append a C-string at the end of a strbuf */
ErrorCode dbc_strbufAppendCstr(strbuf* buf, const char* string);
/** Append a char at the end of a strbuf */
ErrorCode dbc_strbufAppendChar(strbuf* buf, char chara);
//ErrorCode dbc_strbufAppendCodepoint(strbuf* buf, codepoint cp);
/** Append arbitrary binary data at the end of a strbuf */
ErrorCode dbc_strbufAppendData(strbuf* buf, const void* data, size_t bytes);
/** Append the entire contents of a stream to a strbuf */
ErrorCode dbc_strbufAppendStream(strbuf* buf, DBCOptStream* stream);

#if DBC_OS_WINDOWS
ErrorCode dbc_strbufAppendWChar(strbuf* buf, wchar_t chara);
ErrorCode dbc_strbufAppendWCstr(strbuf* buf, wchar_t* string);
#endif


ErrorCode dbc_strbufRollChar(strbuf* buf, char chara);
bool dbc_strbufStartsWith(const strbuf* buf, const char* text);


/** Check if a strbuf contains a specific one-byte character */
bool dbc_strbufContainsChar(const strbuf* buf, char character);
/** Get the index of the first occurrence of a character in the strbuf
* @return The index of the character, or -1 if not found
*/
ssize_t dbc_strbufFind(const strbuf* buf, const char* needle);

/** Check if a strbuf ends with a specific one-byte character */
bool dbc_strbufEndsWithChar(const strbuf* buf, char chara);

/** Remove characters from the end of a strbuf */
void dbc_strbufRemove(strbuf* buf, size_t amt);
/** Remove characters from the beginning of a strbuf */
void dbc_strbufRemoveBegin(strbuf* buf, size_t amt);
/** Remove characters from an arbitrary location in the strbuf */
void dbc_strbufErase(strbuf* buf, size_t index, size_t extent);
/** Trim all ASCII whitespace at the end of a strbuf */
void dbc_strbufTrimEnd(strbuf* buf);
/** Trim all ASCII whitespace at the statrt of a strbuf */
void dbc_strbufTrimStart(strbuf* buf);
/** Trim all ASCII whitespace at the start and end of a strbuf */
void dbc_strbufTrim(strbuf* buf);

/** Check if a strbuf is empty */
bool dbc_strbufEmpty(const strbuf* buf);

/** Read up to expected bytes from a stream into a strbuf */
DBCOptNumber dbc_strbufReadFromStream(strbuf* buf, DBCOptStream* stream, size_t expected);



typedef struct DBCOptSStream {
    DBCOptStream base;
    size_t index;
    size_t len;
    uint8_t type;
} DBCOptSStream;

/** Create a string stream from a C-string */
DBCOptSStream dbc_sstreamFromCstr(const char* string);
/** Create a string stream from a strview* */
DBCOptSStream dbc_sstreamFromStrviewPtr(const strview* string);
/** Create a string stream from a str* */
DBCOptSStream dbc_sstreamFromStrPtr(const str* string);
/** Create a string stream from a strbuf* */
DBCOptSStream dbc_sstreamFromStrbufPtr(const strbuf* string);


#define dbc_strbufAppend(strbuf, string) _Generic(string, \
    char: dbc_strbufAppendChar, \
    int: dbc_strbufAppendChar, \
    char*: dbc_strbufAppendCstr, \
    const char*: dbc_strbufAppendCstr, \
    str*: dbc_strbufAppendStrPtr, \
    const str*: dbc_strbufAppendStrPtr, \
    strview: dbc_strbufAppendStrview, \
    strview*: dbc_strbufAppendStrviewPtr, \
    const strview*: dbc_strbufAppendStrviewPtr \
)(strbuf, string)

#define dbc_strbufInsert(strbuf, index, string) _Generic(string, \
    str: dbc_strbufInsertStr(strbuf, index, string) \
    strview: dbc_strbufInsertStrview(strbuf, index, string) \
    const char* dbc_strbufInsertCstr(strbuf, index, string) \
    char* dbc_strbufInsertCstr(strbuf, index, string) \
)



#if DBC_CSTD >= DBC_CSTD_11 && !defined(DBC_NO_GENERICS)
//[[[GENERICS]]]
#define dbc_isUnicode(string) _Generic((string), \
    char*: dbc_isUnicodeC, \
    const char*: dbc_isUnicodeC, \
    const str*: dbc_isUnicodeStr, \
    const strbuf*: dbc_isUnicodeStrbuf, \
    const strview*: dbc_isUnicodeStrviewPtr, \
    str*: dbc_isUnicodeStr, \
    strbuf*: dbc_isUnicodeStrbuf, \
    strview: dbc_isUnicodeStrview, \
    strview*: dbc_isUnicodeStrviewPtr \
)(string)

#define dbc_strlen(string) _Generic((string), \
    char*: dbc_strlenC, \
    const char*: dbc_strlenC, \
    const str*: dbc_strlenStr, \
    const strbuf*: dbc_strlenStrbuf, \
    const strview*: dbc_strlenStrviewPtr, \
    str*: dbc_strlenStr, \
    strbuf*: dbc_strlenStrbuf, \
    strview: dbc_strlenStrview, \
    strview*: dbc_strlenStrviewPtr \
)(string)

#define dbc_strncpy(dest, src, len) _Generic((src), \
    char*: dbc_strncpyC, \
    const char*: dbc_strncpyC, \
    const str*: dbc_strncpyStr, \
    const strbuf*: dbc_strncpyStrbuf, \
    const strview*: dbc_strncpyStrviewPtr, \
    str*: dbc_strncpyStr, \
    strbuf*: dbc_strncpyStrbuf, \
    strview: dbc_strncpyStrview, \
    strview*: dbc_strncpyStrviewPtr \
)(dest, src, len)

#define dbc_strequal(str1, str2) _Generic((str1), \
    char*: _Generic((str2), \
        char*: dbc_strequalCToC, \
        const char*: dbc_strequalCToC, \
        const str*: dbc_strequalCToStr, \
        const strbuf*: dbc_strequalCToStrbuf, \
        const strview*: dbc_strequalCToStrviewPtr, \
        str*: dbc_strequalCToStr, \
        strbuf*: dbc_strequalCToStrbuf, \
        strview: dbc_strequalCToStrview, \
        strview*: dbc_strequalCToStrviewPtr \
    ), \
    const char*: _Generic((str2), \
        char*: dbc_strequalCToC, \
        const char*: dbc_strequalCToC, \
        const str*: dbc_strequalCToStr, \
        const strbuf*: dbc_strequalCToStrbuf, \
        const strview*: dbc_strequalCToStrviewPtr, \
        str*: dbc_strequalCToStr, \
        strbuf*: dbc_strequalCToStrbuf, \
        strview: dbc_strequalCToStrview, \
        strview*: dbc_strequalCToStrviewPtr \
    ), \
    const str*: _Generic((str2), \
        char*: dbc_strequalStrToC, \
        const char*: dbc_strequalStrToC, \
        const str*: dbc_strequalStrToStr, \
        const strbuf*: dbc_strequalStrToStrbuf, \
        const strview*: dbc_strequalStrToStrviewPtr, \
        str*: dbc_strequalStrToStr, \
        strbuf*: dbc_strequalStrToStrbuf, \
        strview: dbc_strequalStrToStrview, \
        strview*: dbc_strequalStrToStrviewPtr \
    ), \
    const strbuf*: _Generic((str2), \
        char*: dbc_strequalStrbufToC, \
        const char*: dbc_strequalStrbufToC, \
        const str*: dbc_strequalStrbufToStr, \
        const strbuf*: dbc_strequalStrbufToStrbuf, \
        const strview*: dbc_strequalStrbufToStrviewPtr, \
        str*: dbc_strequalStrbufToStr, \
        strbuf*: dbc_strequalStrbufToStrbuf, \
        strview: dbc_strequalStrbufToStrview, \
        strview*: dbc_strequalStrbufToStrviewPtr \
    ), \
    const strview*: _Generic((str2), \
        char*: dbc_strequalStrviewPtrToC, \
        const char*: dbc_strequalStrviewPtrToC, \
        const str*: dbc_strequalStrviewPtrToStr, \
        const strbuf*: dbc_strequalStrviewPtrToStrbuf, \
        const strview*: dbc_strequalStrviewPtrToStrviewPtr, \
        str*: dbc_strequalStrviewPtrToStr, \
        strbuf*: dbc_strequalStrviewPtrToStrbuf, \
        strview: dbc_strequalStrviewPtrToStrview, \
        strview*: dbc_strequalStrviewPtrToStrviewPtr \
    ), \
    str*: _Generic((str2), \
        char*: dbc_strequalStrToC, \
        const char*: dbc_strequalStrToC, \
        const str*: dbc_strequalStrToStr, \
        const strbuf*: dbc_strequalStrToStrbuf, \
        const strview*: dbc_strequalStrToStrviewPtr, \
        str*: dbc_strequalStrToStr, \
        strbuf*: dbc_strequalStrToStrbuf, \
        strview: dbc_strequalStrToStrview, \
        strview*: dbc_strequalStrToStrviewPtr \
    ), \
    strbuf*: _Generic((str2), \
        char*: dbc_strequalStrbufToC, \
        const char*: dbc_strequalStrbufToC, \
        const str*: dbc_strequalStrbufToStr, \
        const strbuf*: dbc_strequalStrbufToStrbuf, \
        const strview*: dbc_strequalStrbufToStrviewPtr, \
        str*: dbc_strequalStrbufToStr, \
        strbuf*: dbc_strequalStrbufToStrbuf, \
        strview: dbc_strequalStrbufToStrview, \
        strview*: dbc_strequalStrbufToStrviewPtr \
    ), \
    strview: _Generic((str2), \
        char*: dbc_strequalStrviewToC, \
        const char*: dbc_strequalStrviewToC, \
        const str*: dbc_strequalStrviewToStr, \
        const strbuf*: dbc_strequalStrviewToStrbuf, \
        const strview*: dbc_strequalStrviewToStrviewPtr, \
        str*: dbc_strequalStrviewToStr, \
        strbuf*: dbc_strequalStrviewToStrbuf, \
        strview: dbc_strequalStrviewToStrview, \
        strview*: dbc_strequalStrviewToStrviewPtr \
    ), \
    strview*: _Generic((str2), \
        char*: dbc_strequalStrviewPtrToC, \
        const char*: dbc_strequalStrviewPtrToC, \
        const str*: dbc_strequalStrviewPtrToStr, \
        const strbuf*: dbc_strequalStrviewPtrToStrbuf, \
        const strview*: dbc_strequalStrviewPtrToStrviewPtr, \
        str*: dbc_strequalStrviewPtrToStr, \
        strbuf*: dbc_strequalStrviewPtrToStrbuf, \
        strview: dbc_strequalStrviewPtrToStrview, \
        strview*: dbc_strequalStrviewPtrToStrviewPtr \
    ) \
)(str1, str2)

#define dbc_strnequal(str1, str2, len) _Generic((str1), \
    char*: _Generic((str2), \
        char*: dbc_strnequalCToC, \
        const char*: dbc_strnequalCToC, \
        const str*: dbc_strnequalCToStr, \
        const strbuf*: dbc_strnequalCToStrbuf, \
        const strview*: dbc_strnequalCToStrviewPtr, \
        str*: dbc_strnequalCToStr, \
        strbuf*: dbc_strnequalCToStrbuf, \
        strview: dbc_strnequalCToStrview, \
        strview*: dbc_strnequalCToStrviewPtr \
    ), \
    const char*: _Generic((str2), \
        char*: dbc_strnequalCToC, \
        const char*: dbc_strnequalCToC, \
        const str*: dbc_strnequalCToStr, \
        const strbuf*: dbc_strnequalCToStrbuf, \
        const strview*: dbc_strnequalCToStrviewPtr, \
        str*: dbc_strnequalCToStr, \
        strbuf*: dbc_strnequalCToStrbuf, \
        strview: dbc_strnequalCToStrview, \
        strview*: dbc_strnequalCToStrviewPtr \
    ), \
    const str*: _Generic((str2), \
        char*: dbc_strnequalStrToC, \
        const char*: dbc_strnequalStrToC, \
        const str*: dbc_strnequalStrToStr, \
        const strbuf*: dbc_strnequalStrToStrbuf, \
        const strview*: dbc_strnequalStrToStrviewPtr, \
        str*: dbc_strnequalStrToStr, \
        strbuf*: dbc_strnequalStrToStrbuf, \
        strview: dbc_strnequalStrToStrview, \
        strview*: dbc_strnequalStrToStrviewPtr \
    ), \
    const strbuf*: _Generic((str2), \
        char*: dbc_strnequalStrbufToC, \
        const char*: dbc_strnequalStrbufToC, \
        const str*: dbc_strnequalStrbufToStr, \
        const strbuf*: dbc_strnequalStrbufToStrbuf, \
        const strview*: dbc_strnequalStrbufToStrviewPtr, \
        str*: dbc_strnequalStrbufToStr, \
        strbuf*: dbc_strnequalStrbufToStrbuf, \
        strview: dbc_strnequalStrbufToStrview, \
        strview*: dbc_strnequalStrbufToStrviewPtr \
    ), \
    const strview*: _Generic((str2), \
        char*: dbc_strnequalStrviewPtrToC, \
        const char*: dbc_strnequalStrviewPtrToC, \
        const str*: dbc_strnequalStrviewPtrToStr, \
        const strbuf*: dbc_strnequalStrviewPtrToStrbuf, \
        const strview*: dbc_strnequalStrviewPtrToStrviewPtr, \
        str*: dbc_strnequalStrviewPtrToStr, \
        strbuf*: dbc_strnequalStrviewPtrToStrbuf, \
        strview: dbc_strnequalStrviewPtrToStrview, \
        strview*: dbc_strnequalStrviewPtrToStrviewPtr \
    ), \
    str*: _Generic((str2), \
        char*: dbc_strnequalStrToC, \
        const char*: dbc_strnequalStrToC, \
        const str*: dbc_strnequalStrToStr, \
        const strbuf*: dbc_strnequalStrToStrbuf, \
        const strview*: dbc_strnequalStrToStrviewPtr, \
        str*: dbc_strnequalStrToStr, \
        strbuf*: dbc_strnequalStrToStrbuf, \
        strview: dbc_strnequalStrToStrview, \
        strview*: dbc_strnequalStrToStrviewPtr \
    ), \
    strbuf*: _Generic((str2), \
        char*: dbc_strnequalStrbufToC, \
        const char*: dbc_strnequalStrbufToC, \
        const str*: dbc_strnequalStrbufToStr, \
        const strbuf*: dbc_strnequalStrbufToStrbuf, \
        const strview*: dbc_strnequalStrbufToStrviewPtr, \
        str*: dbc_strnequalStrbufToStr, \
        strbuf*: dbc_strnequalStrbufToStrbuf, \
        strview: dbc_strnequalStrbufToStrview, \
        strview*: dbc_strnequalStrbufToStrviewPtr \
    ), \
    strview: _Generic((str2), \
        char*: dbc_strnequalStrviewToC, \
        const char*: dbc_strnequalStrviewToC, \
        const str*: dbc_strnequalStrviewToStr, \
        const strbuf*: dbc_strnequalStrviewToStrbuf, \
        const strview*: dbc_strnequalStrviewToStrviewPtr, \
        str*: dbc_strnequalStrviewToStr, \
        strbuf*: dbc_strnequalStrviewToStrbuf, \
        strview: dbc_strnequalStrviewToStrview, \
        strview*: dbc_strnequalStrviewToStrviewPtr \
    ), \
    strview*: _Generic((str2), \
        char*: dbc_strnequalStrviewPtrToC, \
        const char*: dbc_strnequalStrviewPtrToC, \
        const str*: dbc_strnequalStrviewPtrToStr, \
        const strbuf*: dbc_strnequalStrviewPtrToStrbuf, \
        const strview*: dbc_strnequalStrviewPtrToStrviewPtr, \
        str*: dbc_strnequalStrviewPtrToStr, \
        strbuf*: dbc_strnequalStrviewPtrToStrbuf, \
        strview: dbc_strnequalStrviewPtrToStrview, \
        strview*: dbc_strnequalStrviewPtrToStrviewPtr \
    ) \
)(str1, str2, len)

#define dbc_strprefix(string, prefix) _Generic((string), \
    char*: _Generic((prefix), \
        char*: dbc_strprefixCToC, \
        const char*: dbc_strprefixCToC, \
        const str*: dbc_strprefixCToStr, \
        const strbuf*: dbc_strprefixCToStrbuf, \
        const strview*: dbc_strprefixCToStrviewPtr, \
        str*: dbc_strprefixCToStr, \
        strbuf*: dbc_strprefixCToStrbuf, \
        strview: dbc_strprefixCToStrview, \
        strview*: dbc_strprefixCToStrviewPtr \
    ), \
    const char*: _Generic((prefix), \
        char*: dbc_strprefixCToC, \
        const char*: dbc_strprefixCToC, \
        const str*: dbc_strprefixCToStr, \
        const strbuf*: dbc_strprefixCToStrbuf, \
        const strview*: dbc_strprefixCToStrviewPtr, \
        str*: dbc_strprefixCToStr, \
        strbuf*: dbc_strprefixCToStrbuf, \
        strview: dbc_strprefixCToStrview, \
        strview*: dbc_strprefixCToStrviewPtr \
    ), \
    const str*: _Generic((prefix), \
        char*: dbc_strprefixStrToC, \
        const char*: dbc_strprefixStrToC, \
        const str*: dbc_strprefixStrToStr, \
        const strbuf*: dbc_strprefixStrToStrbuf, \
        const strview*: dbc_strprefixStrToStrviewPtr, \
        str*: dbc_strprefixStrToStr, \
        strbuf*: dbc_strprefixStrToStrbuf, \
        strview: dbc_strprefixStrToStrview, \
        strview*: dbc_strprefixStrToStrviewPtr \
    ), \
    const strbuf*: _Generic((prefix), \
        char*: dbc_strprefixStrbufToC, \
        const char*: dbc_strprefixStrbufToC, \
        const str*: dbc_strprefixStrbufToStr, \
        const strbuf*: dbc_strprefixStrbufToStrbuf, \
        const strview*: dbc_strprefixStrbufToStrviewPtr, \
        str*: dbc_strprefixStrbufToStr, \
        strbuf*: dbc_strprefixStrbufToStrbuf, \
        strview: dbc_strprefixStrbufToStrview, \
        strview*: dbc_strprefixStrbufToStrviewPtr \
    ), \
    const strview*: _Generic((prefix), \
        char*: dbc_strprefixStrviewPtrToC, \
        const char*: dbc_strprefixStrviewPtrToC, \
        const str*: dbc_strprefixStrviewPtrToStr, \
        const strbuf*: dbc_strprefixStrviewPtrToStrbuf, \
        const strview*: dbc_strprefixStrviewPtrToStrviewPtr, \
        str*: dbc_strprefixStrviewPtrToStr, \
        strbuf*: dbc_strprefixStrviewPtrToStrbuf, \
        strview: dbc_strprefixStrviewPtrToStrview, \
        strview*: dbc_strprefixStrviewPtrToStrviewPtr \
    ), \
    str*: _Generic((prefix), \
        char*: dbc_strprefixStrToC, \
        const char*: dbc_strprefixStrToC, \
        const str*: dbc_strprefixStrToStr, \
        const strbuf*: dbc_strprefixStrToStrbuf, \
        const strview*: dbc_strprefixStrToStrviewPtr, \
        str*: dbc_strprefixStrToStr, \
        strbuf*: dbc_strprefixStrToStrbuf, \
        strview: dbc_strprefixStrToStrview, \
        strview*: dbc_strprefixStrToStrviewPtr \
    ), \
    strbuf*: _Generic((prefix), \
        char*: dbc_strprefixStrbufToC, \
        const char*: dbc_strprefixStrbufToC, \
        const str*: dbc_strprefixStrbufToStr, \
        const strbuf*: dbc_strprefixStrbufToStrbuf, \
        const strview*: dbc_strprefixStrbufToStrviewPtr, \
        str*: dbc_strprefixStrbufToStr, \
        strbuf*: dbc_strprefixStrbufToStrbuf, \
        strview: dbc_strprefixStrbufToStrview, \
        strview*: dbc_strprefixStrbufToStrviewPtr \
    ), \
    strview: _Generic((prefix), \
        char*: dbc_strprefixStrviewToC, \
        const char*: dbc_strprefixStrviewToC, \
        const str*: dbc_strprefixStrviewToStr, \
        const strbuf*: dbc_strprefixStrviewToStrbuf, \
        const strview*: dbc_strprefixStrviewToStrviewPtr, \
        str*: dbc_strprefixStrviewToStr, \
        strbuf*: dbc_strprefixStrviewToStrbuf, \
        strview: dbc_strprefixStrviewToStrview, \
        strview*: dbc_strprefixStrviewToStrviewPtr \
    ), \
    strview*: _Generic((prefix), \
        char*: dbc_strprefixStrviewPtrToC, \
        const char*: dbc_strprefixStrviewPtrToC, \
        const str*: dbc_strprefixStrviewPtrToStr, \
        const strbuf*: dbc_strprefixStrviewPtrToStrbuf, \
        const strview*: dbc_strprefixStrviewPtrToStrviewPtr, \
        str*: dbc_strprefixStrviewPtrToStr, \
        strbuf*: dbc_strprefixStrviewPtrToStrbuf, \
        strview: dbc_strprefixStrviewPtrToStrview, \
        strview*: dbc_strprefixStrviewPtrToStrviewPtr \
    ) \
)(string, prefix)

#define dbc_strsuffix(string, suffix) _Generic((string), \
    char*: _Generic((suffix), \
        char*: dbc_strsuffixCToC, \
        const char*: dbc_strsuffixCToC, \
        const str*: dbc_strsuffixCToStr, \
        const strbuf*: dbc_strsuffixCToStrbuf, \
        const strview*: dbc_strsuffixCToStrviewPtr, \
        str*: dbc_strsuffixCToStr, \
        strbuf*: dbc_strsuffixCToStrbuf, \
        strview: dbc_strsuffixCToStrview, \
        strview*: dbc_strsuffixCToStrviewPtr \
    ), \
    const char*: _Generic((suffix), \
        char*: dbc_strsuffixCToC, \
        const char*: dbc_strsuffixCToC, \
        const str*: dbc_strsuffixCToStr, \
        const strbuf*: dbc_strsuffixCToStrbuf, \
        const strview*: dbc_strsuffixCToStrviewPtr, \
        str*: dbc_strsuffixCToStr, \
        strbuf*: dbc_strsuffixCToStrbuf, \
        strview: dbc_strsuffixCToStrview, \
        strview*: dbc_strsuffixCToStrviewPtr \
    ), \
    const str*: _Generic((suffix), \
        char*: dbc_strsuffixStrToC, \
        const char*: dbc_strsuffixStrToC, \
        const str*: dbc_strsuffixStrToStr, \
        const strbuf*: dbc_strsuffixStrToStrbuf, \
        const strview*: dbc_strsuffixStrToStrviewPtr, \
        str*: dbc_strsuffixStrToStr, \
        strbuf*: dbc_strsuffixStrToStrbuf, \
        strview: dbc_strsuffixStrToStrview, \
        strview*: dbc_strsuffixStrToStrviewPtr \
    ), \
    const strbuf*: _Generic((suffix), \
        char*: dbc_strsuffixStrbufToC, \
        const char*: dbc_strsuffixStrbufToC, \
        const str*: dbc_strsuffixStrbufToStr, \
        const strbuf*: dbc_strsuffixStrbufToStrbuf, \
        const strview*: dbc_strsuffixStrbufToStrviewPtr, \
        str*: dbc_strsuffixStrbufToStr, \
        strbuf*: dbc_strsuffixStrbufToStrbuf, \
        strview: dbc_strsuffixStrbufToStrview, \
        strview*: dbc_strsuffixStrbufToStrviewPtr \
    ), \
    const strview*: _Generic((suffix), \
        char*: dbc_strsuffixStrviewPtrToC, \
        const char*: dbc_strsuffixStrviewPtrToC, \
        const str*: dbc_strsuffixStrviewPtrToStr, \
        const strbuf*: dbc_strsuffixStrviewPtrToStrbuf, \
        const strview*: dbc_strsuffixStrviewPtrToStrviewPtr, \
        str*: dbc_strsuffixStrviewPtrToStr, \
        strbuf*: dbc_strsuffixStrviewPtrToStrbuf, \
        strview: dbc_strsuffixStrviewPtrToStrview, \
        strview*: dbc_strsuffixStrviewPtrToStrviewPtr \
    ), \
    str*: _Generic((suffix), \
        char*: dbc_strsuffixStrToC, \
        const char*: dbc_strsuffixStrToC, \
        const str*: dbc_strsuffixStrToStr, \
        const strbuf*: dbc_strsuffixStrToStrbuf, \
        const strview*: dbc_strsuffixStrToStrviewPtr, \
        str*: dbc_strsuffixStrToStr, \
        strbuf*: dbc_strsuffixStrToStrbuf, \
        strview: dbc_strsuffixStrToStrview, \
        strview*: dbc_strsuffixStrToStrviewPtr \
    ), \
    strbuf*: _Generic((suffix), \
        char*: dbc_strsuffixStrbufToC, \
        const char*: dbc_strsuffixStrbufToC, \
        const str*: dbc_strsuffixStrbufToStr, \
        const strbuf*: dbc_strsuffixStrbufToStrbuf, \
        const strview*: dbc_strsuffixStrbufToStrviewPtr, \
        str*: dbc_strsuffixStrbufToStr, \
        strbuf*: dbc_strsuffixStrbufToStrbuf, \
        strview: dbc_strsuffixStrbufToStrview, \
        strview*: dbc_strsuffixStrbufToStrviewPtr \
    ), \
    strview: _Generic((suffix), \
        char*: dbc_strsuffixStrviewToC, \
        const char*: dbc_strsuffixStrviewToC, \
        const str*: dbc_strsuffixStrviewToStr, \
        const strbuf*: dbc_strsuffixStrviewToStrbuf, \
        const strview*: dbc_strsuffixStrviewToStrviewPtr, \
        str*: dbc_strsuffixStrviewToStr, \
        strbuf*: dbc_strsuffixStrviewToStrbuf, \
        strview: dbc_strsuffixStrviewToStrview, \
        strview*: dbc_strsuffixStrviewToStrviewPtr \
    ), \
    strview*: _Generic((suffix), \
        char*: dbc_strsuffixStrviewPtrToC, \
        const char*: dbc_strsuffixStrviewPtrToC, \
        const str*: dbc_strsuffixStrviewPtrToStr, \
        const strbuf*: dbc_strsuffixStrviewPtrToStrbuf, \
        const strview*: dbc_strsuffixStrviewPtrToStrviewPtr, \
        str*: dbc_strsuffixStrviewPtrToStr, \
        strbuf*: dbc_strsuffixStrviewPtrToStrbuf, \
        strview: dbc_strsuffixStrviewPtrToStrview, \
        strview*: dbc_strsuffixStrviewPtrToStrviewPtr \
    ) \
)(string, suffix)

#define dbc_strviewFrom(string) _Generic((string), \
    char*: dbc_strviewFromC, \
    const char*: dbc_strviewFromC, \
    const str*: dbc_strviewFromStr, \
    const strbuf*: dbc_strviewFromStrbuf, \
    const strview*: dbc_strviewFromStrviewPtr, \
    str*: dbc_strviewFromStr, \
    strbuf*: dbc_strviewFromStrbuf, \
    strview: dbc_strviewFromStrview, \
    strview*: dbc_strviewFromStrviewPtr \
)(string)

#define dbc_strviewSlice(string, start, len) _Generic((string), \
    char*: dbc_strviewSliceC, \
    const char*: dbc_strviewSliceC, \
    const str*: dbc_strviewSliceStr, \
    const strbuf*: dbc_strviewSliceStrbuf, \
    const strview*: dbc_strviewSliceStrviewPtr, \
    str*: dbc_strviewSliceStr, \
    strbuf*: dbc_strviewSliceStrbuf, \
    strview: dbc_strviewSliceStrview, \
    strview*: dbc_strviewSliceStrviewPtr \
)(string, start, len)

#define dbc_strdup(alloc, string) _Generic((string), \
    char*: dbc_strdupC, \
    const char*: dbc_strdupC, \
    const str*: dbc_strdupStr, \
    const strbuf*: dbc_strdupStrbuf, \
    const strview*: dbc_strdupStrviewPtr, \
    str*: dbc_strdupStr, \
    strbuf*: dbc_strdupStrbuf, \
    strview: dbc_strdupStrview, \
    strview*: dbc_strdupStrviewPtr \
)(alloc, string)

#define dbc_strcontains(string, needle) _Generic((string), \
    char*: _Generic((needle), \
        char*: dbc_strcontainsCToC, \
        const char*: dbc_strcontainsCToC, \
        const str*: dbc_strcontainsCToStr, \
        const strbuf*: dbc_strcontainsCToStrbuf, \
        const strview*: dbc_strcontainsCToStrviewPtr, \
        str*: dbc_strcontainsCToStr, \
        strbuf*: dbc_strcontainsCToStrbuf, \
        strview: dbc_strcontainsCToStrview, \
        strview*: dbc_strcontainsCToStrviewPtr \
    ), \
    const char*: _Generic((needle), \
        char*: dbc_strcontainsCToC, \
        const char*: dbc_strcontainsCToC, \
        const str*: dbc_strcontainsCToStr, \
        const strbuf*: dbc_strcontainsCToStrbuf, \
        const strview*: dbc_strcontainsCToStrviewPtr, \
        str*: dbc_strcontainsCToStr, \
        strbuf*: dbc_strcontainsCToStrbuf, \
        strview: dbc_strcontainsCToStrview, \
        strview*: dbc_strcontainsCToStrviewPtr \
    ), \
    const str*: _Generic((needle), \
        char*: dbc_strcontainsStrToC, \
        const char*: dbc_strcontainsStrToC, \
        const str*: dbc_strcontainsStrToStr, \
        const strbuf*: dbc_strcontainsStrToStrbuf, \
        const strview*: dbc_strcontainsStrToStrviewPtr, \
        str*: dbc_strcontainsStrToStr, \
        strbuf*: dbc_strcontainsStrToStrbuf, \
        strview: dbc_strcontainsStrToStrview, \
        strview*: dbc_strcontainsStrToStrviewPtr \
    ), \
    const strbuf*: _Generic((needle), \
        char*: dbc_strcontainsStrbufToC, \
        const char*: dbc_strcontainsStrbufToC, \
        const str*: dbc_strcontainsStrbufToStr, \
        const strbuf*: dbc_strcontainsStrbufToStrbuf, \
        const strview*: dbc_strcontainsStrbufToStrviewPtr, \
        str*: dbc_strcontainsStrbufToStr, \
        strbuf*: dbc_strcontainsStrbufToStrbuf, \
        strview: dbc_strcontainsStrbufToStrview, \
        strview*: dbc_strcontainsStrbufToStrviewPtr \
    ), \
    const strview*: _Generic((needle), \
        char*: dbc_strcontainsStrviewPtrToC, \
        const char*: dbc_strcontainsStrviewPtrToC, \
        const str*: dbc_strcontainsStrviewPtrToStr, \
        const strbuf*: dbc_strcontainsStrviewPtrToStrbuf, \
        const strview*: dbc_strcontainsStrviewPtrToStrviewPtr, \
        str*: dbc_strcontainsStrviewPtrToStr, \
        strbuf*: dbc_strcontainsStrviewPtrToStrbuf, \
        strview: dbc_strcontainsStrviewPtrToStrview, \
        strview*: dbc_strcontainsStrviewPtrToStrviewPtr \
    ), \
    str*: _Generic((needle), \
        char*: dbc_strcontainsStrToC, \
        const char*: dbc_strcontainsStrToC, \
        const str*: dbc_strcontainsStrToStr, \
        const strbuf*: dbc_strcontainsStrToStrbuf, \
        const strview*: dbc_strcontainsStrToStrviewPtr, \
        str*: dbc_strcontainsStrToStr, \
        strbuf*: dbc_strcontainsStrToStrbuf, \
        strview: dbc_strcontainsStrToStrview, \
        strview*: dbc_strcontainsStrToStrviewPtr \
    ), \
    strbuf*: _Generic((needle), \
        char*: dbc_strcontainsStrbufToC, \
        const char*: dbc_strcontainsStrbufToC, \
        const str*: dbc_strcontainsStrbufToStr, \
        const strbuf*: dbc_strcontainsStrbufToStrbuf, \
        const strview*: dbc_strcontainsStrbufToStrviewPtr, \
        str*: dbc_strcontainsStrbufToStr, \
        strbuf*: dbc_strcontainsStrbufToStrbuf, \
        strview: dbc_strcontainsStrbufToStrview, \
        strview*: dbc_strcontainsStrbufToStrviewPtr \
    ), \
    strview: _Generic((needle), \
        char*: dbc_strcontainsStrviewToC, \
        const char*: dbc_strcontainsStrviewToC, \
        const str*: dbc_strcontainsStrviewToStr, \
        const strbuf*: dbc_strcontainsStrviewToStrbuf, \
        const strview*: dbc_strcontainsStrviewToStrviewPtr, \
        str*: dbc_strcontainsStrviewToStr, \
        strbuf*: dbc_strcontainsStrviewToStrbuf, \
        strview: dbc_strcontainsStrviewToStrview, \
        strview*: dbc_strcontainsStrviewToStrviewPtr \
    ), \
    strview*: _Generic((needle), \
        char*: dbc_strcontainsStrviewPtrToC, \
        const char*: dbc_strcontainsStrviewPtrToC, \
        const str*: dbc_strcontainsStrviewPtrToStr, \
        const strbuf*: dbc_strcontainsStrviewPtrToStrbuf, \
        const strview*: dbc_strcontainsStrviewPtrToStrviewPtr, \
        str*: dbc_strcontainsStrviewPtrToStr, \
        strbuf*: dbc_strcontainsStrviewPtrToStrbuf, \
        strview: dbc_strcontainsStrviewPtrToStrview, \
        strview*: dbc_strcontainsStrviewPtrToStrviewPtr \
    ) \
)(string, needle)

#define dbc_strfind(string, needle) _Generic((string), \
    char*: _Generic((needle), \
        char*: dbc_strfindCToC, \
        const char*: dbc_strfindCToC, \
        const str*: dbc_strfindCToStr, \
        const strbuf*: dbc_strfindCToStrbuf, \
        const strview*: dbc_strfindCToStrviewPtr, \
        str*: dbc_strfindCToStr, \
        strbuf*: dbc_strfindCToStrbuf, \
        strview: dbc_strfindCToStrview, \
        strview*: dbc_strfindCToStrviewPtr \
    ), \
    const char*: _Generic((needle), \
        char*: dbc_strfindCToC, \
        const char*: dbc_strfindCToC, \
        const str*: dbc_strfindCToStr, \
        const strbuf*: dbc_strfindCToStrbuf, \
        const strview*: dbc_strfindCToStrviewPtr, \
        str*: dbc_strfindCToStr, \
        strbuf*: dbc_strfindCToStrbuf, \
        strview: dbc_strfindCToStrview, \
        strview*: dbc_strfindCToStrviewPtr \
    ), \
    const str*: _Generic((needle), \
        char*: dbc_strfindStrToC, \
        const char*: dbc_strfindStrToC, \
        const str*: dbc_strfindStrToStr, \
        const strbuf*: dbc_strfindStrToStrbuf, \
        const strview*: dbc_strfindStrToStrviewPtr, \
        str*: dbc_strfindStrToStr, \
        strbuf*: dbc_strfindStrToStrbuf, \
        strview: dbc_strfindStrToStrview, \
        strview*: dbc_strfindStrToStrviewPtr \
    ), \
    const strbuf*: _Generic((needle), \
        char*: dbc_strfindStrbufToC, \
        const char*: dbc_strfindStrbufToC, \
        const str*: dbc_strfindStrbufToStr, \
        const strbuf*: dbc_strfindStrbufToStrbuf, \
        const strview*: dbc_strfindStrbufToStrviewPtr, \
        str*: dbc_strfindStrbufToStr, \
        strbuf*: dbc_strfindStrbufToStrbuf, \
        strview: dbc_strfindStrbufToStrview, \
        strview*: dbc_strfindStrbufToStrviewPtr \
    ), \
    const strview*: _Generic((needle), \
        char*: dbc_strfindStrviewPtrToC, \
        const char*: dbc_strfindStrviewPtrToC, \
        const str*: dbc_strfindStrviewPtrToStr, \
        const strbuf*: dbc_strfindStrviewPtrToStrbuf, \
        const strview*: dbc_strfindStrviewPtrToStrviewPtr, \
        str*: dbc_strfindStrviewPtrToStr, \
        strbuf*: dbc_strfindStrviewPtrToStrbuf, \
        strview: dbc_strfindStrviewPtrToStrview, \
        strview*: dbc_strfindStrviewPtrToStrviewPtr \
    ), \
    str*: _Generic((needle), \
        char*: dbc_strfindStrToC, \
        const char*: dbc_strfindStrToC, \
        const str*: dbc_strfindStrToStr, \
        const strbuf*: dbc_strfindStrToStrbuf, \
        const strview*: dbc_strfindStrToStrviewPtr, \
        str*: dbc_strfindStrToStr, \
        strbuf*: dbc_strfindStrToStrbuf, \
        strview: dbc_strfindStrToStrview, \
        strview*: dbc_strfindStrToStrviewPtr \
    ), \
    strbuf*: _Generic((needle), \
        char*: dbc_strfindStrbufToC, \
        const char*: dbc_strfindStrbufToC, \
        const str*: dbc_strfindStrbufToStr, \
        const strbuf*: dbc_strfindStrbufToStrbuf, \
        const strview*: dbc_strfindStrbufToStrviewPtr, \
        str*: dbc_strfindStrbufToStr, \
        strbuf*: dbc_strfindStrbufToStrbuf, \
        strview: dbc_strfindStrbufToStrview, \
        strview*: dbc_strfindStrbufToStrviewPtr \
    ), \
    strview: _Generic((needle), \
        char*: dbc_strfindStrviewToC, \
        const char*: dbc_strfindStrviewToC, \
        const str*: dbc_strfindStrviewToStr, \
        const strbuf*: dbc_strfindStrviewToStrbuf, \
        const strview*: dbc_strfindStrviewToStrviewPtr, \
        str*: dbc_strfindStrviewToStr, \
        strbuf*: dbc_strfindStrviewToStrbuf, \
        strview: dbc_strfindStrviewToStrview, \
        strview*: dbc_strfindStrviewToStrviewPtr \
    ), \
    strview*: _Generic((needle), \
        char*: dbc_strfindStrviewPtrToC, \
        const char*: dbc_strfindStrviewPtrToC, \
        const str*: dbc_strfindStrviewPtrToStr, \
        const strbuf*: dbc_strfindStrviewPtrToStrbuf, \
        const strview*: dbc_strfindStrviewPtrToStrviewPtr, \
        str*: dbc_strfindStrviewPtrToStr, \
        strbuf*: dbc_strfindStrviewPtrToStrbuf, \
        strview: dbc_strfindStrviewPtrToStrview, \
        strview*: dbc_strfindStrviewPtrToStrviewPtr \
    ) \
)(string, needle)

#define dbc_strfindNext(string, needle, prev) _Generic((string), \
    char*: _Generic((needle), \
        char*: dbc_strfindNextCToC, \
        const char*: dbc_strfindNextCToC, \
        const str*: dbc_strfindNextCToStr, \
        const strbuf*: dbc_strfindNextCToStrbuf, \
        const strview*: dbc_strfindNextCToStrviewPtr, \
        str*: dbc_strfindNextCToStr, \
        strbuf*: dbc_strfindNextCToStrbuf, \
        strview: dbc_strfindNextCToStrview, \
        strview*: dbc_strfindNextCToStrviewPtr \
    ), \
    const char*: _Generic((needle), \
        char*: dbc_strfindNextCToC, \
        const char*: dbc_strfindNextCToC, \
        const str*: dbc_strfindNextCToStr, \
        const strbuf*: dbc_strfindNextCToStrbuf, \
        const strview*: dbc_strfindNextCToStrviewPtr, \
        str*: dbc_strfindNextCToStr, \
        strbuf*: dbc_strfindNextCToStrbuf, \
        strview: dbc_strfindNextCToStrview, \
        strview*: dbc_strfindNextCToStrviewPtr \
    ), \
    const str*: _Generic((needle), \
        char*: dbc_strfindNextStrToC, \
        const char*: dbc_strfindNextStrToC, \
        const str*: dbc_strfindNextStrToStr, \
        const strbuf*: dbc_strfindNextStrToStrbuf, \
        const strview*: dbc_strfindNextStrToStrviewPtr, \
        str*: dbc_strfindNextStrToStr, \
        strbuf*: dbc_strfindNextStrToStrbuf, \
        strview: dbc_strfindNextStrToStrview, \
        strview*: dbc_strfindNextStrToStrviewPtr \
    ), \
    const strbuf*: _Generic((needle), \
        char*: dbc_strfindNextStrbufToC, \
        const char*: dbc_strfindNextStrbufToC, \
        const str*: dbc_strfindNextStrbufToStr, \
        const strbuf*: dbc_strfindNextStrbufToStrbuf, \
        const strview*: dbc_strfindNextStrbufToStrviewPtr, \
        str*: dbc_strfindNextStrbufToStr, \
        strbuf*: dbc_strfindNextStrbufToStrbuf, \
        strview: dbc_strfindNextStrbufToStrview, \
        strview*: dbc_strfindNextStrbufToStrviewPtr \
    ), \
    const strview*: _Generic((needle), \
        char*: dbc_strfindNextStrviewPtrToC, \
        const char*: dbc_strfindNextStrviewPtrToC, \
        const str*: dbc_strfindNextStrviewPtrToStr, \
        const strbuf*: dbc_strfindNextStrviewPtrToStrbuf, \
        const strview*: dbc_strfindNextStrviewPtrToStrviewPtr, \
        str*: dbc_strfindNextStrviewPtrToStr, \
        strbuf*: dbc_strfindNextStrviewPtrToStrbuf, \
        strview: dbc_strfindNextStrviewPtrToStrview, \
        strview*: dbc_strfindNextStrviewPtrToStrviewPtr \
    ), \
    str*: _Generic((needle), \
        char*: dbc_strfindNextStrToC, \
        const char*: dbc_strfindNextStrToC, \
        const str*: dbc_strfindNextStrToStr, \
        const strbuf*: dbc_strfindNextStrToStrbuf, \
        const strview*: dbc_strfindNextStrToStrviewPtr, \
        str*: dbc_strfindNextStrToStr, \
        strbuf*: dbc_strfindNextStrToStrbuf, \
        strview: dbc_strfindNextStrToStrview, \
        strview*: dbc_strfindNextStrToStrviewPtr \
    ), \
    strbuf*: _Generic((needle), \
        char*: dbc_strfindNextStrbufToC, \
        const char*: dbc_strfindNextStrbufToC, \
        const str*: dbc_strfindNextStrbufToStr, \
        const strbuf*: dbc_strfindNextStrbufToStrbuf, \
        const strview*: dbc_strfindNextStrbufToStrviewPtr, \
        str*: dbc_strfindNextStrbufToStr, \
        strbuf*: dbc_strfindNextStrbufToStrbuf, \
        strview: dbc_strfindNextStrbufToStrview, \
        strview*: dbc_strfindNextStrbufToStrviewPtr \
    ), \
    strview: _Generic((needle), \
        char*: dbc_strfindNextStrviewToC, \
        const char*: dbc_strfindNextStrviewToC, \
        const str*: dbc_strfindNextStrviewToStr, \
        const strbuf*: dbc_strfindNextStrviewToStrbuf, \
        const strview*: dbc_strfindNextStrviewToStrviewPtr, \
        str*: dbc_strfindNextStrviewToStr, \
        strbuf*: dbc_strfindNextStrviewToStrbuf, \
        strview: dbc_strfindNextStrviewToStrview, \
        strview*: dbc_strfindNextStrviewToStrviewPtr \
    ), \
    strview*: _Generic((needle), \
        char*: dbc_strfindNextStrviewPtrToC, \
        const char*: dbc_strfindNextStrviewPtrToC, \
        const str*: dbc_strfindNextStrviewPtrToStr, \
        const strbuf*: dbc_strfindNextStrviewPtrToStrbuf, \
        const strview*: dbc_strfindNextStrviewPtrToStrviewPtr, \
        str*: dbc_strfindNextStrviewPtrToStr, \
        strbuf*: dbc_strfindNextStrviewPtrToStrbuf, \
        strview: dbc_strfindNextStrviewPtrToStrview, \
        strview*: dbc_strfindNextStrviewPtrToStrviewPtr \
    ) \
)(string, needle, prev)

#define dbc_strtok(string, delimiter) _Generic((string), \
    char*: _Generic((delimiter), \
        char*: dbc_strtokCToC, \
        const char*: dbc_strtokCToC, \
        const str*: dbc_strtokCToStr, \
        const strbuf*: dbc_strtokCToStrbuf, \
        const strview*: dbc_strtokCToStrviewPtr, \
        str*: dbc_strtokCToStr, \
        strbuf*: dbc_strtokCToStrbuf, \
        strview: dbc_strtokCToStrview, \
        strview*: dbc_strtokCToStrviewPtr \
    ), \
    const char*: _Generic((delimiter), \
        char*: dbc_strtokCToC, \
        const char*: dbc_strtokCToC, \
        const str*: dbc_strtokCToStr, \
        const strbuf*: dbc_strtokCToStrbuf, \
        const strview*: dbc_strtokCToStrviewPtr, \
        str*: dbc_strtokCToStr, \
        strbuf*: dbc_strtokCToStrbuf, \
        strview: dbc_strtokCToStrview, \
        strview*: dbc_strtokCToStrviewPtr \
    ), \
    const str*: _Generic((delimiter), \
        char*: dbc_strtokStrToC, \
        const char*: dbc_strtokStrToC, \
        const str*: dbc_strtokStrToStr, \
        const strbuf*: dbc_strtokStrToStrbuf, \
        const strview*: dbc_strtokStrToStrviewPtr, \
        str*: dbc_strtokStrToStr, \
        strbuf*: dbc_strtokStrToStrbuf, \
        strview: dbc_strtokStrToStrview, \
        strview*: dbc_strtokStrToStrviewPtr \
    ), \
    const strbuf*: _Generic((delimiter), \
        char*: dbc_strtokStrbufToC, \
        const char*: dbc_strtokStrbufToC, \
        const str*: dbc_strtokStrbufToStr, \
        const strbuf*: dbc_strtokStrbufToStrbuf, \
        const strview*: dbc_strtokStrbufToStrviewPtr, \
        str*: dbc_strtokStrbufToStr, \
        strbuf*: dbc_strtokStrbufToStrbuf, \
        strview: dbc_strtokStrbufToStrview, \
        strview*: dbc_strtokStrbufToStrviewPtr \
    ), \
    const strview*: _Generic((delimiter), \
        char*: dbc_strtokStrviewPtrToC, \
        const char*: dbc_strtokStrviewPtrToC, \
        const str*: dbc_strtokStrviewPtrToStr, \
        const strbuf*: dbc_strtokStrviewPtrToStrbuf, \
        const strview*: dbc_strtokStrviewPtrToStrviewPtr, \
        str*: dbc_strtokStrviewPtrToStr, \
        strbuf*: dbc_strtokStrviewPtrToStrbuf, \
        strview: dbc_strtokStrviewPtrToStrview, \
        strview*: dbc_strtokStrviewPtrToStrviewPtr \
    ), \
    str*: _Generic((delimiter), \
        char*: dbc_strtokStrToC, \
        const char*: dbc_strtokStrToC, \
        const str*: dbc_strtokStrToStr, \
        const strbuf*: dbc_strtokStrToStrbuf, \
        const strview*: dbc_strtokStrToStrviewPtr, \
        str*: dbc_strtokStrToStr, \
        strbuf*: dbc_strtokStrToStrbuf, \
        strview: dbc_strtokStrToStrview, \
        strview*: dbc_strtokStrToStrviewPtr \
    ), \
    strbuf*: _Generic((delimiter), \
        char*: dbc_strtokStrbufToC, \
        const char*: dbc_strtokStrbufToC, \
        const str*: dbc_strtokStrbufToStr, \
        const strbuf*: dbc_strtokStrbufToStrbuf, \
        const strview*: dbc_strtokStrbufToStrviewPtr, \
        str*: dbc_strtokStrbufToStr, \
        strbuf*: dbc_strtokStrbufToStrbuf, \
        strview: dbc_strtokStrbufToStrview, \
        strview*: dbc_strtokStrbufToStrviewPtr \
    ), \
    strview: _Generic((delimiter), \
        char*: dbc_strtokStrviewToC, \
        const char*: dbc_strtokStrviewToC, \
        const str*: dbc_strtokStrviewToStr, \
        const strbuf*: dbc_strtokStrviewToStrbuf, \
        const strview*: dbc_strtokStrviewToStrviewPtr, \
        str*: dbc_strtokStrviewToStr, \
        strbuf*: dbc_strtokStrviewToStrbuf, \
        strview: dbc_strtokStrviewToStrview, \
        strview*: dbc_strtokStrviewToStrviewPtr \
    ), \
    strview*: _Generic((delimiter), \
        char*: dbc_strtokStrviewPtrToC, \
        const char*: dbc_strtokStrviewPtrToC, \
        const str*: dbc_strtokStrviewPtrToStr, \
        const strbuf*: dbc_strtokStrviewPtrToStrbuf, \
        const strview*: dbc_strtokStrviewPtrToStrviewPtr, \
        str*: dbc_strtokStrviewPtrToStr, \
        strbuf*: dbc_strtokStrviewPtrToStrbuf, \
        strview: dbc_strtokStrviewPtrToStrview, \
        strview*: dbc_strtokStrviewPtrToStrviewPtr \
    ) \
)(string, delimiter)

#define dbc_strtokNext(delimiter, prev) _Generic((delimiter), \
    char*: dbc_strtokNextC, \
    const char*: dbc_strtokNextC, \
    const str*: dbc_strtokNextStr, \
    const strbuf*: dbc_strtokNextStrbuf, \
    const strview*: dbc_strtokNextStrviewPtr, \
    str*: dbc_strtokNextStr, \
    strbuf*: dbc_strtokNextStrbuf, \
    strview: dbc_strtokNextStrview, \
    strview*: dbc_strtokNextStrviewPtr \
)(delimiter, prev)
//[[[END]]]
#endif




#ifdef DBC_INTERNAL
#include "dbc/core/vector.h"

#if DBC_AVX512_BW
int __dbc_vmemcmpAVX512(const void* m1, const void* m2, size_t len);
bool __isUnicodeFixedAVX512(const char* text, size_t len);
#endif

#if DBC_AVX2
int __dbc_vmemcmpAVX(const void* m1, const void* m2, size_t len);
bool __isUnicodeFixedAVX2(const char* text, size_t len);
bool __dbc_isUnicodeDynamicAVX(const char* text);
size_t __dbc_strlenAVX(const char* string);
#endif

#if DBC_SSE
int __dbc_vmemcmpSSE(const void* m1, const void* m2, size_t len);
bool __dbc_isUnicodeFixedSSE(const char* text, size_t len);
bool __dbc_isUnicodeDynamicSSE(const char* text);
size_t __dbc_strlenSSE(const char* string);
#endif

/** Check a fixed length part of a string for unicode contents
 * @param text The text to check
 * @param len The amount to check
 * @return true if unicode is present, false otherwise
 */
bool __dbc_isUnicodeFixed(const char* text, size_t len);

/** Check a string until null terminator for unicode contents
 * @param text The text to check
 * @return true if unicode is present, false otherwise
 */
bool __dbc_isUnicodeDynamic(const char* text);

void __dbc_lazyEvalUnicodeStrviewPtr(strview* view);

bool __dbc_strequalFA(size_t len, const char* s1, const char* s2);
bool __dbc_strequalDA(const char* s1, const char* s2);
bool __dbc_strequalCA(size_t len, const char* s1, const char* s2);
bool __dbc_strprefixDA(const char* s1, const char* s2);
bool __dbc_strsuffixFA(const char* string, const char* suffix, size_t stringlen, size_t suffixlen);
size_t __dbc_strncpy(char* dest, const char* src, size_t bufsize, size_t maxcopy);
str* __dbc_strdup(DBCAllocator* a, const char* start, size_t len);
strview __dbc_strviewSlice(const char* string, size_t stringLen, size_t start, size_t sliceLen);
size_t __dbc_strlen(const char* string);
#endif

CPPEND

#if __cplusplus
#define dbc_strbufStack __dbc_strbufStack

DBC_FORCE_INLINE strbuf __dbc_strbufStack(size_t size) {
    strbuf buf;
    buf.allocator = nullptr;
    buf.buflen = size - 1;
    buf.bufavail = size - 1;
    buf.data = static_cast<char*>(alloca(size));
    memset(buf.data, 0, size);
    buf.overflowPolicy = STRBUF_APPEND_PARTIAL;
    return buf;
}

#endif

#if defined(__cplusplus) && !defined(DBC_NO_TEMPLATES)
//[[[TEMPLATES]]]
//[[[END]]]
#endif

#endif //DBC_STRING_H
