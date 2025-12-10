#ifndef DBC_STRESS1_H
#define DBC_STRESS1_H

// Basic macro definitions
#define SIMPLE_MACRO 42
#define MACRO_WITH_PARAM(x) (x + 1)
#define MACRO_WITH_MULTIPLE_PARAMS(x, y) ((x) * (y))
#define EMPTY_MACRO
#define STRINGIZE(x) #x
#define CONCAT(a, b) a##b

// Nested macro definitions
#define OUTER(x) MACRO_WITH_PARAM(x)
#define NESTED_MATH(x) MACRO_WITH_PARAM(SIMPLE_MACRO + x)

// Complex conditional tests
#if defined(SIMPLE_MACRO)
    static const int test1 = 1;
#else
    static const int test1 = 0;
#endif

#if !defined(UNDEFINED_MACRO)
    static const int test2 = 1;
#elif defined(SIMPLE_MACRO)
    static const int test2 = 0;
#else
    static const int test2 = -1;
#endif

// Nested conditionals
#if defined(SIMPLE_MACRO)
    #if SIMPLE_MACRO == 42
        static const int test3 = 1;
    #else
        static const int test3 = 0;
    #endif
#endif

// Complex expressions
#if (SIMPLE_MACRO + 8) / 2 == 25
    static const int test4 = 1;
#endif

// Test macro expansion in conditionals
#if MACRO_WITH_PARAM(41) == 42
    static const int test5 = 1;
#endif

// Test multiple branch conditionals
#if defined(UNDEFINED_MACRO_1)
    static const int test6 = 0;
#elif defined(UNDEFINED_MACRO_2)
    static const int test6 = -1;
#elif defined(SIMPLE_MACRO)
    static const int test6 = 1;
#else
    static const int test6 = -2;
#endif

// Test concatenation and stringization
#define BUILD_IDENTIFIER(prefix, num) prefix##num
static const char* test_string = STRINGIZE(BUILD_IDENTIFIER(test, 7));

// Test recursive macro expansion
#define LEVEL1(x) LEVEL2(x)
#define LEVEL2(x) LEVEL3(x)
#define LEVEL3(x) (x + SIMPLE_MACRO)

static const int recursive_test = LEVEL1(10);

// Test complex arithmetic in conditionals
#if ((SIMPLE_MACRO << 1) + (SIMPLE_MACRO >> 2)) > 80
    static const int test8 = 1;
#endif

// Test boolean operations
#if defined(SIMPLE_MACRO) && !defined(UNDEFINED_MACRO) || SIMPLE_MACRO == 42
    static const int test9 = 1;
#endif

// Test function-like macro edge cases
#define WEIRD_MACRO(x) x
#define EMPTY_ARGS()
#define VARIADIC_TEST(...) #__VA_ARGS__

// Test macro redefinition
#undef SIMPLE_MACRO
#define SIMPLE_MACRO 43

// Final complex conditional to test everything
#if defined(SIMPLE_MACRO) && \
    MACRO_WITH_PARAM(SIMPLE_MACRO - 1) == SIMPLE_MACRO && \
    NESTED_MATH(0) > 40
    static const int final_test = 1;
#endif

#endif //DBC_STRESS1_H
