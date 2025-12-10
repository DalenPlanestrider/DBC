#ifndef DBC_LOG_H
#define DBC_LOG_H

#include "dbc/core/core.h"
#include "dbc/core/stream.h"
#include "dbc/system/os.h" // to get exit
#include "dbc/core/string.h"

CPPGUARD

// The maximum length of a tag in a format string, such as {tag}
#define DBC_MAX_TAG_LENGTH 64

// The maximum length of a modifier in a format string, such as {tag:modifier}
#define DBC_MAX_MODIFIER_LEN 16

// The maximum number of printer types
#define DBC_MAX_PRINT_TYPES 2048

// The size of the stdout buffer
#define DBC_PRINT_BUF_SIZE 4096


struct DBCPrintBuffer;
typedef struct DBCPrintBuffer DBCPrintBuffer;

struct DBCPrintBuffer {
    void (*pushChar)(DBCPrintBuffer* self, char chara);
    void (*pushCstr)(DBCPrintBuffer* self, const char* text, size_t len);
    void (*flush)(DBCPrintBuffer* self);
};


/* Default Format strings provided are shown below. use them exactly as shown, don't
* use any qualifiers (i.e. const, static, volatile, etc).
*
* Numeric types support the x modifier (like {int:x}) to print in hexadecimal
*
*      {bool}                      - print true/false
*      {void*}                     - print a pointer's address
*      {char*}                     - print a C-string.
*      {char}                      - print a character literal (formats escape sequences, so would output \n for example)
*                                    however, can use nofmt modifier (like {char:nofmt}) to not format escape sequences
*      {int8_t}                    - print an 8 bit signed integer
*      {unsigned char}/{uin8t_t}   - print an 8 bit unsigned integer
*      {short}/{int16_t}           - print a 16 bit signed integer
*      {unsigned short}/{uint16_t} - print a 16 bit unsigned integer
*      {int}/{int32_t}             - print a 32 bit signed integer
*      {unsigned int}/{uint32_t}   - print a 32 bit unsigned integer
*      {long}/{int64_t}            - print a 64 bit signed integer
*      {unsigned long}/{uint64_t}  - print a 64 bit unsigned integer
*      {float}                     - a 32 bit floating point number
*      {double}                    - a 64 bit floating point number
*      {str*}                      - print a DBC string, from its pointer (strings can't be passed by value)
*      {strview*}                  - print a DBC string view, from its pointer
*      {strview}                   - print a DBC string view, from its value
*      {strbuf*}                   - print a DBC string buffer, from its pointer (buffers can't be passed by value)
*      {code}                      - print an errorcode's name from is value (i.e. pass in 0, get ERR_SUCCESS, etc)
*      {size_t}                    - print the system's unsigned size_t
*      {ssize_t}                   - print the system's signed size_t
*      {bytes}                     - given a uint64_t value in bytes, print it like 10.27MiB and such
*                                    use the modifier mb (like {bytes:mb}) for SI units, like MB
*      {mat4}                      - a mat4 from the linalg header
*      {indent}                    - a uint32_t of how deep to indent
*      {codeno}                    - the actual numeric value of a code
*      {backtrace*}                - A backtrace* from debug.h
*
* These ones are platform specific, and not guaranteed to be available
*      {debug_pagechain}           - The addresses/sizes of a linked list of pages
*/


/** The signature for a user defined formatter function
* @param buffer The buffer to write to
* @param arg The list with the next arg being what you should process
* @param modifier The string that comes after the ':' - Always a valid string, may be empty, though
*/
typedef void (*DBCPrettyPrinter)(DBCPrintBuffer* buffer, va_list* arg, const char* modifier);

/** Register a user-defined formatter for printing
* @param tag A string where len > 0 && len <= DBC_MAX_TAG_LEN. Can't contain :
* @param printer The function that will be called when the tag is encountered
*/
ErrorCode dbc_formatTagRegister(const char* tag, DBCPrettyPrinter printer);

/** Equivalent of snprintf, format a string to an output buffer. Does not null terminate.
* If a tag isn't recognized, it outputs /?\ at the location of the tag.
* If a tag is invalid (such as being empty), it outputs /!\ at the location of the tag
* @param buf The buffer to write to
* @param maxWrite The maximum amount of bytes to write
* @param fmt The format string
* @param ... Any args to use for the format string
* @return The number of bytes actually written
*/
size_t dbc_format(char* buf, size_t maxWrite, const char* fmt, ...);

/** Equivalent of vsnprintf, format a string to an output buffer. Does not null terminate.
* If a tag isn't recognized, it outputs /?\ At the location of the tag.
* If a tag is invalid (such as being empty), it ouputs /!\ at the location of the tag
* @param buf The buffer to write to
* @param maxWrite The maximum amount of bytes to write
* @param fmt The format string
* @param args Any args to use for the format string
* @return The number of bytes actually written
*/
size_t dbc_vformat(char* buf, size_t maxWrite, const char* fmt, va_list* args);


/** Equivalent of printf, print a formatted string to stdout. Automatically inserts a newline
* unless the text ends with !\\n.
* If a tag isn't recognized, it outputs /?\ At the location of the tag.
* If a tag is invalid (such as being empty), it outputs /!\ at the location of the tag
* @param fmt The format string
* @param ... Any args to use for the format string
*/
void dbc_print(const char* fmt, ...);

/** Equivalent of vprintf, print a formatted string to stdout. Automatically inserts a newline
* unless the text ends with !\\n.
* If a tag isn't recognized, it outputs /?\ At the location of the tag.
* If a tag is invalid (such as being empty), it outputs /!\ at the location of the tag
* @param fmt The format string
* @param args Any args to use for the format string
*/
void dbc_vprint(const char* fmt, va_list* args);

/** printCompose is a bit weird, there's no equivalent in conventional printing.
* It is used when writing a custom printer, to print a value of another type while doing so.
*
* So, suppose you're printing a struct, and you run into a uint32_t, you might call
* printCompose(buffer, "uint32_t", mystruct->value); inside your custom printer
*
* @param buffer The buffer you received in your printer
* @param tag Precisely the tag text of the type you want to print, without brackets
* @param ... ONLY the single argument you want printed
*/
void dbc_printCompose(DBCPrintBuffer* buffer, const char* tag, ...);

/** The same as printCompose, but for varargs
* @param buffer The buffer you received in your printer
* @param tag Precisely the tag text of the type you want to print, without brackets
* @param args An arg list of exactly ONE item
*/
void dbc_printVCompose(DBCPrintBuffer* buffer, const char* tag, va_list* args);

/** The same as printCompose, but with a modifier.
*
* @param buffer The buffer you received in your printer
* @param tag Precisely the tag text of the type you want to print, without brackets
* @param modifier The modifier to use. Can be an empty string, but must NOT be null
* @param ... ONLY the single argument you want printed
*/
void dbc_printComposeMod(DBCPrintBuffer* buffer, const char* tag, const char* modifier, ...);


/** The same as printCompose, but for varargs with a modifier
* @param buffer The buffer you received in your printer
* @param tag Precisely the tag text of the type you want to print, without brackets
* @param modifier The modifier to use. Can be an empty string, but must NOT be null
* @param args An arg list of exactly ONE item
*/
void dbc_printVComposeMod(DBCPrintBuffer* buffer, const char* tag, const char* modifier, va_list* args);


ErrorCode dbc_vstrbufFormat(strbuf* buf, const char* msg, va_list* args);

ErrorCode strbufFormat(strbuf* buf, const char* msg, ...);


#define DBC_LOGLEVEL_VERBOSE 0
#define DBC_LOGLEVEL_TRACE 1
#define DBC_LOGLEVEL_INFO 2
#define DBC_LOGLEVEL_WARN 3
#define DBC_LOGLEVEL_ERROR 4
#define DBC_LOGLEVEL_FATAL 5

#define DBC_LOGACTION_CONSUME 0
#define DBC_LOGACTION_FULLPRINT 0x3
#define DBC_LOGACTION_ONLYSTDOUT 0x1
#define DBC_LOGACTION_ONLYFILE 0x2

#define DBC_CORE_LOG 0

#ifndef DBC_CORE_LOG_LEVEL
    #if DBC_DEBUG
        #define DBC_CORE_LOG_LEVEL DBC_LOGLEVEL_TRACE
    #else
        #define DBC_CORE_LOG_LEVEL DBC_LOGLEVEL_INFO
    #endif
#endif

typedef uint32_t DBCLog;

/** The signature of a log's parameter hook, which is called before the log formats its arguments into a string
* @param logid The id of the log to use
* @param level The level of the current message
* @param msg The format string or message
* @param params The parameters passed in
* @return Should return a DBC_LOGACTION describing how to proceed
*/
typedef uint8_t (*DBCLogParamHook)(DBCLog logid, uint8_t level, const char* msg, va_list* params);

/** The signature of a log's text hook, which is called right before outputting the text.
* @param logid The id of the log to use
* @param level The level of the current message
* @param msg The full text to output
*/
typedef void (*DBCLogTextHook)(DBCLog logid, uint8_t level, const char* msg);

/** Create a logger
* @param name The name of the logger. Max 32 chars, any more will be truncated.
* @param logLevel The DBC_LOGLEVEL of the logger.
* @param logOut (out parameter) The returned logger. The DBC core logger if invalid
* @return ERR_SUCCESS - on success
* @return ERR_INSUFFICIENT_SPACE - if no more logs can be crated
* @return ERR_ILLEGAL_PARAMS - if name is NUlL or empty, loglevel is invalid, or logOut is NULL
*/
ErrorCode dbc_logCreate(const char* name, uint8_t logLevel, DBCLog* logOut);

/** Destroy a log
 * @param log The log to destroy
 * @return ERR_SUCCESS - on success
 * @return ERR_NO_MATCH - if not found
 */
ErrorCode  dbc_logDestroy(DBCLog log);

/** Write some text to a logger. Uses DBC print functionality for formatting
* @param logid The logger to write to
* @param level The level of this message
* @param ... Any format arguments
*/
void dbc_logWrite(DBCLog logid, uint8_t level, const char* msg, ...);

/** Write some text to a logger. Uses DBC print functionality for formatting
* @param logid The logger to write to
* @param level The level of this message
* @param args A list of format arguments
*/
void dbc_logvWrite(DBCLog logid, uint8_t level, const char* msg, va_list* args);

/** Bind a file to a logger, any writes to the log will also write to the file
* @param logid The logger to bind
* @param path The path to the file to bind
*/
ErrorCode dbc_logBindFile(DBCLog logid, strview path);

/** Install a parameter hook for the logger
* @param logid The logger to hook
* @param hook The hook to install
*/
void dbc_logHookParams(DBCLog logid, DBCLogParamHook hook);

/** Install a text hook for the logger
* @param logid The logger to hook
* @param hook The hook to install
*/
void dbc_logHookText(DBCLog logid, DBCLogTextHook hook);

/** Set a loggers level
* @param logid The logger to set the level on
* @param level The DBC_LOGLEVEL to set it to
* @return ERR_SUCCESS - on success
* @return ERR_ILLEGAL_PARAMS - for an invalid level
* @return ERR_NO_MATCH - for a log that can't be found
*/
ErrorCode dbc_logSetLevel(DBCLog logid, uint8_t level);

/** Retrieve a loggers level
* @param logid The logger to rertrieve the level of
* @return The level to retrieve. DBC_LOGLEVEL_VERBOSE on failure
*/
uint8_t dbc_logGetLevel(DBCLog logid);

#if DBC_ENABLE_LOGGING
    #include "dbc/core/debug.h"

    #define DBC_VERBOSE(...)   dbc_logWrite(DBC_CORE_LOG, DBC_LOGLEVEL_VERBOSE,  __VA_ARGS__)
    #define DBC_TRACE(...)     dbc_logWrite(DBC_CORE_LOG, DBC_LOGLEVEL_TRACE, __VA_ARGS__)
    #define DBC_INFO(...)      dbc_logWrite(DBC_CORE_LOG, DBC_LOGLEVEL_INFO, __VA_ARGS__)
    #define DBC_WARN(...)      dbc_logWrite(DBC_CORE_LOG, DBC_LOGLEVEL_WARN, __VA_ARGS__)
    #define DBC_ERROR(...)     dbc_logWrite(DBC_CORE_LOG, DBC_LOGLEVEL_ERROR, __VA_ARGS__)
    #define DBC_FATAL(...)     dbc_logWrite(DBC_CORE_LOG, DBC_LOGLEVEL_FATAL, __VA_ARGS__)
#else
    #define DBC_VERBOSE(...)
    #define DBC_TRACE(...)
    #define DBC_INFO(...)
    #define DBC_WARN(...)
    #define DBC_ERROR(...)
    #define DBC_FATAL(...)     dbc_logWrite(DBC_CORE_LOG, DBC_LOGLEVEL_FATAL, __VA_ARGS__);
#endif

#if DBC_ENABLE_ASSERTS

    /** Assert a condition to be true. On failure, exit with a message and backtrace. */
    #define DBC_ASSERT(cond, ...) if (!(cond)) { \
         DBC_SCRATCH_PUSH(); \
         DBCBacktrace* trace = dbc_backtraceInit(dbc_globalAllocator()); \
         DBC_FATAL(__VA_ARGS__); \
         if (trace) { \
            DBC_FATAL("{backtrace*}", trace); \
            dbc_free(dbc_globalAllocator(), trace); \
         } \
         DBC_SCRATCH_POP(); \
         dbc_exit(1); \
    }
#else
    #define DBC_ASSERT(cond, ...)
#endif


#ifdef DBC_INTERNAL
ErrorCode __dbc_constructor_print(void);
ErrorCode __dbc_constructor_log(void);
ErrorCode __dbc_destructor_print(void);
ErrorCode __dbc_destructor_log(void);
#endif

CPPEND
#endif //DBC_LOG_H
