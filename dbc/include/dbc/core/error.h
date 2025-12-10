#ifndef DBC_ERROR_H
#define DBC_ERROR_H

// Range 0-100000 is reserved for DBC
// Range 100000-200000 is reserved for applications
#define ERR_SUCCESS 0               // No error occurred
#define ERR_ALLOC_FAIL 1            // An allocation could not be completed
#define ERR_ILLEGAL_PARAMS 2        // A function call's parameters are not legal
#define ERR_SYSCALL_FAIL 3          // A call to the OS layer failed
#define ERR_INVALID_STATE 4         // An operation could not be completed, because the state it operates on is invalid - treat as user error
#define ERR_LOGIC_TRAP 5            // The code that implements this operation has violated an internal constraint - treat as an assertion failure
#define ERR_NOT_IMPLEMENTED 6       // A placeholder for an operation that is intended to be supported, but isn't yet
#define ERR_STACK_OVERFLOW 7        // A recursive operation has hit a depth limit
#define ERR_INSUFFICIENT_SPACE 8    // An operation that operates on a fixed-size buffer ran out of space
#define ERR_TRY_AGAIN 9             // An operation temporarily failed. Commonly used in threading scenarios
#define ERR_NO_MATCH 10             // The search operation did not find the needle
#define ERR_ALLOC_UNSUITABLE 11     // The allocator can't be used for this purpose
#define ERR_NOT_HANDLED 12          // The operation understood the request, but refused it
#define ERR_FILE_EXISTS 13          // A file X operation was attempted, but the file exists already
#define ERR_FILE_WRONG_TYPE 14      // A file operation was attempted, but the operation doesn't match the type
#define ERR_NO_SUCH_SYMBOL 15       // A symbol lookup was requested in a piece of executable code, but it wasn't found
#define ERR_NO_ALLOCATOR 16         // An allocator was required (either potentially default, or supplied), but none was available
#define ERR_BAD_ENVIRON 17          // Some functionality was not available on the system
#define ERR_WRONG_TYPE 18           // The object is valid, and the operation is valid, but it can't be done on that type of object
#define ERR_CASCADING 19            // A system or libc operation failed, but it didn't return an errorcode, so all we can do is return this
#define ERR_COMMAND_INVALID 20      // A command stream contained a command that the backend understood, but refused
#define ERR_COMMAND_UNKNOWN 21      // A command stream contained a command that the backend did not understand
#define ERR_FILE_NOT_FOUND 22       // The requested file could not be located
#define ERR_SOFT_FAIL 23            // The operation did fail, but the code doing it thinks that's not important, so continue or stop with success, if possible
#define ERR_STREAM_CLOSED 24        // Everyone out. Stream's closed.
#define ERR_PARSE_FAIL 25           // The format of the text/stream could not be parsed
#define ERR_OPT_INVALID 26          // An optional type passed in is in an invalid state
#define ERR_END_OF_STREAM 27        // A stream of a fixed size hit the end, no more reads permitted.
#define ERR_NOT_ALLOWED 28          // Permissions are insufficient for the requested operation
#define ERR_AMBIGUOUS 29            // The requested operation is ambiguous, or would create an ambiguity that can't be resolved
#define ERR_ALREADY_INIT 30         // A module or object was attempted to be initialized, but it already is
#define ERR_NO_MATERIAL 31          // An operation that requires a composite material doesn't have one/a matching one
#define ERR_NO_SHADER 32            // An operation that requires a shader doesn't have one/a matching one
#define ERR_NO_TEXTURE 33           // An operation that specified a texture doesn't have one
#define ERR_NO_MESH 34              // An operation that specified a mesh doesn't have one
#define ERR_NOT_SUPPORTED 35        // A property or operation of an object isn't supported
#define ERR_LIBRARY_CALL_FAIL 36    // A call into a dynamically loaded library has failed
#define ERR_NUMERIC_OVERFLOW 37     // An operation would cause a numeric overflow
#define ERR_UNREACHABLE 38          // A piece of code that should be unreachable was executed
#define ERR_NOT_INITIALIZED 39      // The object or data was never initialized
#define ERR_NO_DATA 40              // An operation that would provide some data can't be completed because there is no data
#define ERR_CONTAINER_FAIL 41       // A container operation failed, but didn't return an error code we can forward
#define ERR_TIMEOUT 42              // A timed operation could not be completed in the given time. Depending on context, might not be a failure
#define ERR_COMPILED_WITHOUT_SUPPORT 43 // DBC was compiled without support for this operation
#define ERR_LIBRARY_NOT_FOUND 44    // DBC wanted to load an external library, but it couldn't be found
#define ERR_LIBRARY_LOAD_FAILED 45  // DBC attempted to load a library, but was unable to load all the required symbols
#define ERR_NO_BACKEND 46           // An operation attempted to load one or more backends, but all failed
#define ERR_COMPILATION_FAILED 47   // A process which requires compiling source to binary or bytecode has failed
#define ERR_UNEXPECTED_DATA_END 48  // A parser or reading stream hit an end to the data it was reading when it expected more
#define ERR_IN_USE 49               // The device or object is in use, and can't be changed in this way at the moment
#define ERR_UNHANDLED_CASE 50       // A configuration arose that the code doesn't support. Common for example when translating enums between library barriers.
#define ERR_ILLEGAL_INSTRUCTION 51  // A bytecode VM has encountered an illegal instruction
#define ERR_NO_FONT 52              // An operation that specified a font doesn't have one
#define ERR_INVALID_HARDWARE_DEVICE 53 // An invalid device was selected, or a device was in an invalid state
#define ERR_USE_AFTER_FREE 54       // A system has detected you are attempting to use or reference data after its destruction
#define ERR_WIN_ENCODING 55         // Windows did a stupid while handling a utf-8/utf-16 translation
#define ERR_CONTEXT_REQUIRED 56     // The function requires a context with these parameters, but none was provided
#define ERR_NO_TEXT 57              // The requested text object was not found by the renderer
#define ERR_NO_GLYPH 58             // One or more glyphs were missing from the font, and no default glyph was available
#define ERR_OUT_OF_BOUNDS 59        // An operation attempted to access data outside the bounds of the object
#define ERR_PUSH_DATA_MISMATCH 60   // A shader required a push constant that the draw command couldn't supply
#define ERR_UNSUPPORTED_SHADER_LANG 61 // This renderer backend doesn't support this shader language
#define ERR_NO_COMPILER 62          // An operation that would have required compilation failed because no compiler is available
#define ERR_NO_GPU_ALLOCATOR 63     // A render system that needs a GPU allocator has none/failed to init any
#define ERR_NO_SUITABLE_MEMORY 64   // An operation that needed a particular kind of memory didn't have that kind
#define ERR_SECURITY_REJECT 65      // The provided data is legal in some contexts, but is rejected in this secure context (ex: .. path components in a vfs)
#define ERR_NO_EXTENSION 66         // The path has no extension
#define ERR_MISSING_VULKAN_EXTENSION 76 // This vulkan renderer required an extension that was not present
#define ERR_INVALID_CONFIGURATION 77 // This configuration isn't supported by this object/service
#define ERR_UNSUPPORTED_SHADER_STAGE 78 // This backend doesn't support one or more of the types of shader stages supplied
#define ERR_WINDOW_NOT_SUPPORTED 79  // This renderer can't draw on this type of window
#define ERR_MISSING_EGL_EXTENSION 80 // A required EGL extension is missing
#define ERR_UNSUPPORTED_MESH_LAYOUT 81 // This mesh has a layout that this renderer can't use
#define ERR_UNKNOWN_RESOURCE_TYPE 82 // This resource is of an unkown type to the system

#define DBC_USER_ERR_OFFSET 100000
// Define your errors like
// #define MY_ERROR DBC_USER_ERR_OFFSET + 1
// #define MY_OTHER DBC_USER_ERR_OFFSET + 2
// Or just use the numbers directly, this just makes it impossible to do them wrong

// Namespaced errors idea:
/* [Sign Bit][Module ID - 21 bits][Error - 10 bits]
 *
 * The general idea would be any negative error code (as indicated by having the sign bit set) is a namespaced
 * error. For a namespaced error, only the bottom 10 bits are the actual error code, and the middle 21
 * are the ID of the module that the error belongs to.
 *
 * These bit counts provide 1024 error codes to the module, and 2,097,150 possible modules. (That last number is minus
 * two because module 0 is DBC, and module 1 is the app).
 *
 * The way this would work is on module load, DBC would generate a module ID for it, and it would be responsibility
 * of the module to save that id, use it when generating its errorcodes. An example might look like:
 *
 * static uint32_t myModID;
 * #define ERR_MY_ERROR -(myModID | 1)
 * #define ERR_OTHER_ERROR -(myModID | 2)
 *
 * void dbc_moduleEntry(uint32_t modid) {
 *     myModID = modid << 10;
 * }
 *
 * ErrorCode someOp() {
 *     return ERR_MY_ERROR;
 * }
 *
 */


#endif //DBC_ERROR_H
