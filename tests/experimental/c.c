#define DBC_TEST_NO_ENTRYPOINT
#include <dbc/core/test.h>
#include <dbc/experimental/c/clanguage.h>

DBCCCompiler compiler;
DBCAllocator* a;

TEST(vardecl1) {
    strview s = dbc_svlit("int x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE int",
        "  IDENTIFIER x",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl2) {
    strview s = dbc_svlit("const int x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE const int",
        "  IDENTIFIER x",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl3) {
    strview s = dbc_svlit("const volatile int x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE const volatile int",
        "  IDENTIFIER x",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl4) {
    strview s = dbc_svlit("int* x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE int",
        "  POINTER",
        "   IDENTIFIER x",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl5) {
    strview s = dbc_svlit("const int* x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE const int",
        "  POINTER",
        "   IDENTIFIER x",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl6) {
    strview s = dbc_svlit("const volatile int* x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE const volatile int",
        "  POINTER",
        "   IDENTIFIER x",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl7) {
    strview s = dbc_svlit("int* const x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE int",
        "  POINTER const",
        "   IDENTIFIER x",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl8) {
    strview s = dbc_svlit("int* const volatile x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE int",
        "  POINTER const volatile",
        "   IDENTIFIER x",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl9) {
    strview s = dbc_svlit("volatile int* const x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE volatile int",
        "  POINTER const",
        "   IDENTIFIER x",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl10) {
    strview s = dbc_svlit("volatile const int* volatile const x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE const volatile int",
        "  POINTER const volatile",
        "   IDENTIFIER x",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl11) {
    strview s = dbc_svlit("_Atomic restrict volatile const int* _Atomic restrict volatile const x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE const atomic restrict volatile int",
        "  POINTER const atomic restrict volatile",
        "   IDENTIFIER x",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl12) {
    strview s = dbc_svlit("int** x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE int",
        "  POINTER",
        "   POINTER",
        "    IDENTIFIER x",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl13) {
    strview s = dbc_svlit("const int** x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE const int",
        "  POINTER",
        "   POINTER",
        "    IDENTIFIER x",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl14) {
    strview s = dbc_svlit("int* const * x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE int",
        "  POINTER const",
        "   POINTER",
        "    IDENTIFIER x",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl15) {
    strview s = dbc_svlit("int** const x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE int",
        "  POINTER",
        "   POINTER const",
        "    IDENTIFIER x",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl16) {
    strview s = dbc_svlit("const volatile int * const volatile * const volatile x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE const volatile int",
        "  POINTER const volatile",
        "   POINTER const volatile",
        "    IDENTIFIER x",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl17) {
    strview s = dbc_svlit("char character;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE char",
        "  IDENTIFIER character",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl18) {
    strview s = dbc_svlit("const char* string;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE const char",
        "  POINTER",
        "   IDENTIFIER string",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl19) {
    strview s = dbc_svlit("extern int number;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL extern",
        "  TYPE int",
        "  IDENTIFIER number",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl20) {
    strview s = dbc_svlit("static int number;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL static",
        "  TYPE int",
        "  IDENTIFIER number",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl21) {
    strview s = dbc_svlit("register int number;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL register",
        "  TYPE int",
        "  IDENTIFIER number",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl22) {
    strview s = dbc_svlit("auto int number;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL auto",
        "  TYPE int",
        "  IDENTIFIER number",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(vardecl23) {
    strview s = dbc_svlit("void illegal;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE void",
        "  IDENTIFIER illegal",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}


TEST(vardecl24) {
    strview s = dbc_svlit("long x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE long",
        "  IDENTIFIER x",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(vardecl25) {
    strview s = dbc_svlit("long int x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE long int",
        "  IDENTIFIER x",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(vardecl26) {
    strview s = dbc_svlit("unsigned char x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE unsigned char",
        "  IDENTIFIER x",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(vardecl27) {
    strview s = dbc_svlit("unsigned long long int x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE unsigned long long int",
        "  IDENTIFIER x",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(vardecl28) {
    strview s = dbc_svlit("long long unsigned int x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE unsigned long long int",
        "  IDENTIFIER x",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(vardecl29) {
    strview s = dbc_svlit("long unsigned long int x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE unsigned long long int",
        "  IDENTIFIER x",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(vardecl30) {
    strview s = dbc_svlit("long long unsigned x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE unsigned long long int",
        "  IDENTIFIER x",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(vardecl31) {
    strview s = dbc_svlit("const long x;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " VAR_DECL",
        "  TYPE const long int",
        "  IDENTIFIER x",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}


TEST(funcdecl1) {
    strview s = dbc_svlit("void f();");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " FUNC_DECL",
        "  TYPE void",
        "  IDENTIFIER f",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(funcdecl2) {
    strview s = dbc_svlit("short f();");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " FUNC_DECL",
        "  TYPE short",
        "  IDENTIFIER f",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(funcdecl3) {
    strview s = dbc_svlit("unsigned short f();");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " FUNC_DECL",
        "  TYPE unsigned short",
        "  IDENTIFIER f",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(funcdecl4) {
    strview s = dbc_svlit("float f(double param);");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " FUNC_DECL",
        "  TYPE float",
        "  IDENTIFIER f",
        "  PARAMLIST",
        "   PARAM_DECL",
        "    TYPE double",
        "    IDENTIFIER param",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool eq = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(eq, "ASTs aren't equal");
}

TEST(funcdecl5) {
    strview s = dbc_svlit("float* f();");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " FUNC_DECL",
        "  POINTER",
        "   TYPE float",
        "  IDENTIFIER f",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(funcdecl6) {
    strview s = dbc_svlit("const float* f();");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " FUNC_DECL",
        "  POINTER",
        "   TYPE const float",
        "  IDENTIFIER f",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(funcdecl7) {
    strview s = dbc_svlit("float* const f();");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " FUNC_DECL",
        "  POINTER const",
        "   TYPE float",
        "  IDENTIFIER f",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(funcdecl8) {
    strview s = dbc_svlit("inline float* f();");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " FUNC_DECL inline",
        "  POINTER",
        "   TYPE float",
        "  IDENTIFIER f",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(funcdecl9) {
    strview s = dbc_svlit("_Noreturn float* f();");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " FUNC_DECL noreturn",
        "  POINTER",
        "   TYPE float",
        "  IDENTIFIER f",
        NULL
    );

    ASSERT(dbc_castEqual(ocast.value, expected, NULL), "ASTs aren't equal");
}

TEST(funcdecl10) {
    strview s = dbc_svlit("auto extern register static constexpr thread_local inline _Noreturn long* f();");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " FUNC_DECL auto extern register static constexpr thread_local inline noreturn",
        "  POINTER",
        "   TYPE long",
        "  IDENTIFIER f",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(funcdecl11) {
    strview s = dbc_svlit("auto extern register static constexpr thread_local inline _Noreturn long* f();");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid, "Parsing failed with code: {code}", ocast.code);

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " FUNC_DECL auto extern register static constexpr thread_local inline noreturn",
        "  POINTER",
        "   TYPE long",
        "  IDENTIFIER f",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(funcdecl12) {
    strview s = dbc_svlit("void f(int x, const char* y);");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " FUNC_DECL",
        "  TYPE void",
        "  IDENTIFIER f",
        "  PARAMLIST",
        "   PARAM_DECL",
        "    TYPE int",
        "    IDENTIFIER x",
        "   PARAM_DECL",
        "    TYPE const char",
        "    POINTER",
        "     IDENTIFIER y",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(funcdecl13) {
    strview s = dbc_svlit("void f(int x, const char* y, ...);");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " FUNC_DECL",
        "  TYPE void",
        "  IDENTIFIER f",
        "  PARAMLIST",
        "   PARAM_DECL",
        "    TYPE int",
        "    IDENTIFIER x",
        "   PARAM_DECL",
        "    TYPE const char",
        "    POINTER",
        "     IDENTIFIER y",
        "   VARARG",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(funcdecl14) {
    strview s = dbc_svlit("auto extern register static constexpr thread_local inline _Noreturn void f(int x, const char* y, ...);");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " FUNC_DECL auto extern register static constexpr thread_local inline noreturn",
        "  TYPE void",
        "  IDENTIFIER f",
        "  PARAMLIST",
        "   PARAM_DECL",
        "    TYPE int",
        "    IDENTIFIER x",
        "   PARAM_DECL",
        "    TYPE const char",
        "    POINTER",
        "     IDENTIFIER y",
        "   VARARG",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(funcdecl15) {
    strview s = dbc_svlit("const void* volatile f(int x, const char* y, ...);");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " FUNC_DECL",
        "  POINTER volatile",
        "   TYPE const void",
        "  IDENTIFIER f",
        "  PARAMLIST",
        "   PARAM_DECL",
        "    TYPE int",
        "    IDENTIFIER x",
        "   PARAM_DECL",
        "    TYPE const char",
        "    POINTER",
        "     IDENTIFIER y",
        "   VARARG",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(funcdecl16) {
    strview s = dbc_svlit("inline _Noreturn auto extern register static constexpr thread_local const void* volatile f(int x, const char* y, ...);");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " FUNC_DECL auto extern register static constexpr thread_local inline noreturn",
        "  POINTER volatile",
        "   TYPE const void",
        "  IDENTIFIER f",
        "  PARAMLIST",
        "   PARAM_DECL",
        "    TYPE int",
        "    IDENTIFIER x",
        "   PARAM_DECL",
        "    TYPE const char",
        "    POINTER",
        "     IDENTIFIER y",
        "   VARARG",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(typedefdecl1) {
    strview s = dbc_svlit("typedef int number;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " TYPEDEF_DECL",
        "  TYPE int",
        "  IDENTIFIER number",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(typedefdecl2) {
    strview s = dbc_svlit("typedef const int number;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " TYPEDEF_DECL",
        "  TYPE const int",
        "  IDENTIFIER number",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(typedefdecl3) {
    strview s = dbc_svlit("typedef int* number;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " TYPEDEF_DECL",
        "  POINTER",
        "   TYPE int",
        "  IDENTIFIER number",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(typedefdecl4) {
    strview s = dbc_svlit("typedef const int* number;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " TYPEDEF_DECL",
        "  POINTER",
        "   TYPE const int",
        "  IDENTIFIER number",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(typedefdecl5) {
    strview s = dbc_svlit("typedef int* const number;");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " TYPEDEF_DECL",
        "  POINTER const",
        "   TYPE int",
        "  IDENTIFIER number",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(structdecl1) {
    strview s = dbc_svlit("struct number { int x; };");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " STRUCT_DECL",
        "  IDENTIFIER number",
        "  STRUCT_FIELD_LIST",
        "   STRUCT_FIELD",
        "    TYPE int",
        "    IDENTIFIER x",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}

TEST(structdecl2) {
    strview s = dbc_svlit("struct number { int x; bool y; };");
    DBCOptCASTNode ocast = dbc_ccompilerParseText(&compiler, s);
    ASSERT(ocast.valid,
        "Parsing failed with code: {code}\n    Cause: {str*}",
        ocast.code,
        compiler.errors[compiler.errCount - 1].message
    );

    DBCCASTNode* expected = dbc_castDSL(&compiler, a,
        "TRANSLATION_UNIT",
        " STRUCT_DECL",
        "  IDENTIFIER number",
        "  STRUCT_FIELD_LIST",
        "   STRUCT_FIELD",
        "    TYPE int",
        "    IDENTIFIER x",
        "   STRUCT_FIELD",
        "    TYPE bool",
        "    IDENTIFIER y",
        NULL
    );

    DBCCASTNode* nodes[2];
    bool assert = dbc_castEqual(ocast.value, expected, nodes);

    ASSERT(assert, "ASTs aren't equal");
}


int main(int argc, char** argv) {
    ErrorCode code;
    dbc_init(argc, argv);
    DBC_SCRATCH_PUSH();
    a = dbc_scratchAllocator();
    try(dbc_ccompilerInit(&compiler, NULL)) {
        dbc_print("Failed to init compiler: {code}", code);
        return 1;
    }
    dbc_runTests();
    dbc_ccompilerDeinit(&compiler);
    DBC_SCRATCH_POP();
    dbc_deinit();
    return 0;
}