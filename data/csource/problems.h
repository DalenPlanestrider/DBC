#define STRINGIZE(x) #x
#define BUILD_IDENTIFIER(prefix, num) prefix##num
static const char* test_string = STRINGIZE(BUILD_IDENTIFIER(test, 7));
