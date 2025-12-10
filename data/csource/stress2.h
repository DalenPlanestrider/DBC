#define BASIC ok
#define NOPARAM() ok
#define VARARG(...) __VA_ARGS__
#define VARSTR(...) #__VA_ARGS__
#define PRINT(msg, ...) printf(msg, __VA_ARGS__)
#define OPRINT(msg, ...) printf(msg __VA_OPT__(,) __VA_ARGS__)

BASIC            // should output ok
BASIC()          // should output ok()
NOPARAM          // should output NOPARAM
NOPARAM()        // should output ok()
//VARARG
VARARG(1)        // should output 1
VARARG(1, 2, 3)  // should output 1, 2, 3
PRINT("should error")
PRINT("shouldn't error", 8);
OPRINT("O shouldn't error");
OPRINT("O shouldn't error", 9);
