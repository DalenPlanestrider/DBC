#define DBC_TEST_NO_ENTRYPOINT
#define DBC_INTERNAL
#include <dbc/core/test.h>
#include <dbc/system/time.h>
#include <dbc/math/rng.h>
#include <dbc/core/string.h>

DBCMersenne mt;

#define MIN_BUFFER_SIZE 16
//#define FIXED_SEED /* seed goes here */
//#define SINGLE_TEST

char hb1[8192];
char hb2[8192];

void rngBuffer(char* dest, size_t bufsize) {
    for(size_t i = 0; i < bufsize; i++) {
        dest[i] = (char)('a' + dbc_mersennei32Range(&mt, 0, 25));
    }
}

bool bufsequal(char* d1, char* d2, size_t len) {
    for(size_t i = 0; i < len; i++) {
        if (d1[i] != d2[i]) { return false; }
    }

    return true;
}

/** Generate two buffers, guaranteeing that they are not prefixes of each other
 *
 * @param d1 dest 1
 * @param d2 dest 2
 * @param s1 output size chosen for 1
 * @param s2 output size chosen for 2
 * @param m1 max size for 1
 * @param m2 max size for 2
 */
void rngTwoBufs(char* d1, char* d2, size_t* s1, size_t* s2, size_t m1, size_t m2) {
    DBC_ASSERT(m1 >= MIN_BUFFER_SIZE && m2 >= MIN_BUFFER_SIZE, "Buffer too small");

    size_t len1;
    size_t len2;

    size_t tries = 0;

    do {
        memset(d1, 0, m1);
        memset(d2, 0, m2);

        len1 = dbc_mersennei32Range(&mt, MIN_BUFFER_SIZE, m1 - 1);
        len2 = dbc_mersennei32Range(&mt, MIN_BUFFER_SIZE, m2 - 1);

        rngBuffer(d1, len1);
        rngBuffer(d2, len2);

        tries++;
    } while(bufsequal(d1, d2, MIN(len1, len2)) && tries < 1000);

    DBC_ASSERT(tries < 1000, "Couldn't get a unique buffer in 1000 tries, did you init the rng?")

    *s1 = len1;
    *s2 = len2;
}

TEST(memcmp) {
    char buf1[256];
    char buf2[256];
    size_t len1, len2;

    rngTwoBufs(buf1, buf2, &len1, &len2, sizeof(buf1), sizeof(buf2));

    #if DBC_SSE
    ASSERT(__dbc_vmemcmpSSE(buf1, buf1, len1) == 0, "SSE memcmp failed for self compare");
    ASSERT(__dbc_vmemcmpSSE(buf1, buf2, MIN(len1, len2)) != 0, "SSE memcmp matched different memory");
    #endif

    #if DBC_AVX2
    ASSERT(__dbc_vmemcmpAVX(buf1, buf1, len1) == 0, "AVX memcmp failed for self compare");
    ASSERT(__dbc_vmemcmpAVX(buf1, buf2, MIN(len1, len2)) != 0, "AVX memcmp matched different memory");
    #endif

    #if DBC_AVX512_BW
    ASSERT(__dbc_vmemcmpAVX512(hb1, hb1, sizeof(hb1)) == 0, "AVX512 memcmp failed for self compare");
    ASSERT(__dbc_vmemcmpAVX512(hb1, hb2, MIN(sizeof(hb1), sizeof(hb2))) != 0, "AVX512 memcmp matched different memory");
    #endif

    // This section is designed to throw the data out of alignment to test alignment handling
    size_t badVal1 = 3;
    size_t badVal2 = 7;

    #if DBC_SSE
    ASSERT(__dbc_vmemcmpSSE(buf1 + badVal1, buf1 + badVal1, len1 - badVal1) == 0, "SSE memcmp failed for self compare unaligned");
    ASSERT(__dbc_vmemcmpSSE(buf1 + badVal1, buf2 + badVal2, MIN(len1 - badVal1, len2 - badVal2)) != 0, "SSE memcmp matched different memory unaligned");
    #endif

    #if DBC_AVX2
    ASSERT(__dbc_vmemcmpAVX(buf1 + badVal1, buf1 + badVal1, len1 - badVal1) == 0, "AVX memcmp failed for self compare unaligned");
    ASSERT(__dbc_vmemcmpAVX(buf1 + badVal1, buf2 + badVal2, MIN(len1 - badVal1, len2 - badVal2)) != 0, "AVX memcmp matched different memory unaligned");
    #endif

    #if DBC_AVX512_BW
    ASSERT(__dbc_vmemcmpAVX512(hb1 + badVal1, hb1 + badVal1, sizeof(hb1) - badVal1) == 0, "AVX512 memcmp failed for self compare unaligned");
    ASSERT(__dbc_vmemcmpAVX512(hb1 + badVal1, hb2 + badVal2, MIN(sizeof(hb1) - badVal1, sizeof(hb2) - badVal2)) != 0, "AVX512 memcmp matched different memory unaligned");
    #endif
}

TEST(strdup) {
    char b1[128] = {0};
    size_t len1 = dbc_mersennei32Range(&mt, MIN_BUFFER_SIZE, sizeof(b1) - 1);
    rngBuffer(b1, len1);

    str* string = dbc_strdupC(dbc_globalAllocator(), b1);

    ASSERT(string, "Failed to allocate string in strdup")
    ASSERT(string->len == len1, "String has incorrect length");
    ASSERT(dbc_memcmp(string->data, b1, len1) == 0, "String has incorrect data")

    dbc_free(string->allocator, string);
}

TEST(strviewFrom) {
    char b1[128] = {0};
    size_t len1 = dbc_mersennei32Range(&mt, MIN_BUFFER_SIZE, sizeof(b1) - 1);
    rngBuffer(b1, len1);

    strview string = dbc_strviewFromC(b1);

    ASSERT(string.len == len1, "String has incorrect length");
    ASSERT(dbc_memcmp(string.data, b1, len1) == 0, "String has incorrect data")
}

TEST(strviewslice) {
    char b1[128] = {0};
    size_t len1 = dbc_mersennei32Range(&mt, MIN_BUFFER_SIZE, sizeof(b1) - 1);
    rngBuffer(b1, len1);

    size_t start = 2;
    size_t vlen = (len1 - start) / 2;

    strview v = dbc_strviewSliceC(b1, start, vlen);
    ASSERT(v.len == vlen, "Slice has incorrect length");
    ASSERT(dbc_memcmp(v.data, b1 + start, vlen) == 0, "Slice has incorrect data");
}

TEST(strbufbasic) {
    char b1[128] = {0};
    size_t len1 = dbc_mersennei32Range(&mt, MIN_BUFFER_SIZE, sizeof(b1) - 1);
    rngBuffer(b1, len1);

    strbuf buf = dbc_strbufStack(sizeof(b1) + 1);
    dbc_strbufAppendCstr(&buf, b1);

    ASSERT(dbc_memcmp(b1, buf.data, len1) == 0, "strbuf doesn't contain exact match");
}

TEST(strlen) {
    char b1[128] = {0};
    size_t len1 = dbc_mersennei32Range(&mt, MIN_BUFFER_SIZE, sizeof(b1) - 1);
    rngBuffer(b1, len1);
    ASSERT(dbc_strlenC(b1) == len1, "C-string strlen didn't match");

    strview b2 = dbc_strviewFromC(b1);
    ASSERT(dbc_strlenStrview(b2) == len1, "strview strlen didn't match");
    ASSERT(dbc_strlenStrviewPtr(&b2) == len1, "strview* strlen didn't match");


    str* b3 = dbc_strdupC(dbc_globalAllocator(), b1);
    ASSERT(dbc_strlenStr(b3) == len1, "str* strlen didn't match");
    dbc_free(b3->allocator, b3);

    strbuf b4 = dbc_strbufStack(sizeof(b1) + 1);
    dbc_strbufAppendCstr(&b4, b1);
    ASSERT(dbc_strlenStrbuf(&b4) == len1, "strbuf* strlen didn't match");
}

TEST(strncpy) {
    char buf1[128] = {0};
    char buf2[128] = {0};
    size_t len = dbc_mersennei32Range(&mt, MIN_BUFFER_SIZE, sizeof(buf1) - 1);
    rngBuffer(buf1, len);

    size_t cpyLen = dbc_strncpyC(buf2, buf1, sizeof(buf2));

    ASSERT(dbc_memcmp(buf1, buf2, len) == 0, "Strings don't match");
    ASSERT(cpyLen == len, "Didn't copy the full buffer");
}

TEST(isunicode) {
    const char* test1 = "This is some ASCII text";
    const char* test2 = "ただし、このテキストには Unicode が含まれています。";

    ASSERT(dbc_isUnicodeC(test1) == false, "ASCII text came back as having unicode");
    ASSERT(dbc_isUnicodeC(test2) == true, "Unicode text came back as not having unicode");
}

TEST(strequal) {
    char buf1[128] = {0};
    char buf2[128] = {0};
    char buf3[128] = {0};

    size_t l1, l2;
    rngTwoBufs(buf1, buf2, &l1, &l2, sizeof(buf1), sizeof(buf2));
    dbc_strncpyC(buf3, buf2, sizeof(buf3));

    ASSERT(dbc_strequalCToC(buf1, buf2) == false, "Strings shouldn't have matched, did");
    ASSERT(dbc_strequalCToC(buf2, buf3) == true, "Strings should have matched, didn't");
}

TEST(strnequal) {
    char buf1[128] = {0};
    char buf2[128] = {0};
    char buf3[256] = {0};

    char* writeHead = buf3;

    size_t l1, l2;
    rngTwoBufs(buf1, buf2, &l1, &l2, sizeof(buf1), sizeof(buf2));

    writeHead += dbc_strncpyC(writeHead, buf2, sizeof(buf3) / 2);
    writeHead += dbc_strncpyC(writeHead, buf1, sizeof(buf3) / 2);

    ASSERT(dbc_strnequalCToC(buf3, buf2, l2) == true, "Buffer didn't match sub-string");
    ASSERT(dbc_strnequalCToC(buf3, buf1, l1) == false, "Buffer matched sub-string it shouldn't have");

    const char* text = "This is some text";
    strview v1 = dbc_svlit("This is some text plus some extra");
    v1.len = dbc_strlenC(text);

    ASSERT(dbc_strequalCToStrview(text, v1) == true, "View and text didn't match")
}

TEST(strprefix) {
    char buf1[128] = {0};
    char buf2[128] = {0};
    char buf3[256] = {0};

    char* writeHead = buf3;

    size_t l1, l2;
    rngTwoBufs(buf1, buf2, &l1, &l2, sizeof(buf1), sizeof(buf2));

    writeHead += dbc_strncpyC(writeHead, buf2, sizeof(buf3) / 2);
    writeHead += dbc_strncpyC(writeHead, buf1, sizeof(buf3) / 2);

    ASSERT(dbc_strprefixCToC(buf3, buf2) == true, "Buffer didn't match prefix");
    ASSERT(dbc_strprefixCToC(buf3, buf1) == false, "Buffer matched prefix it shouldn't have");
}

TEST(strsuffix) {
    char buf1[128] = {0};
    char buf2[128] = {0};
    char buf3[256] = {0};

    char* writeHead = buf3;

    size_t l1, l2;
    rngTwoBufs(buf1, buf2, &l1, &l2, sizeof(buf1), sizeof(buf2));

    writeHead += dbc_strncpyC(writeHead, buf2, sizeof(buf3) / 2);
    writeHead += dbc_strncpyC(writeHead, buf1, sizeof(buf3) / 2);

    ASSERT(dbc_strsuffixCToC(buf3, buf2) == false, "Buffer matched suffix it shouldn't have");
    ASSERT(dbc_strsuffixCToC(buf3, buf1) == true, "Buffer didn't match suffix");
}

TEST(strcontains) {
    const char* t1 = "Testing";

    ASSERT(dbc_strcontainsCToC(t1, "wow") == false, "String matched containing string it shouldn't have");
    ASSERT(dbc_strcontainsCToC(t1, "e") == true, "String didn't match containing e it should have");
    ASSERT(dbc_strcontainsCToC(t1, "ing") == true, "String didn't match containing ing it should have");
}

TEST(strfind) {
    const char* json =
"{\n"
"   \"object\":\n {"
"       \"data\": 37"
"   }"
"}";

    ssize_t index = dbc_strfindCToC(json, "{");
    ASSERT(index == 0 && json[index] == '{', "Didn't find first {");

    index = dbc_strfindNextCToC(json, "{", index);
    ASSERT(index == 16 && json[index] == '{', "Didn't find second {")

    index = dbc_strfindNextCToC(json, "{", index);
    ASSERT(index == -1, "Found third { ?")

    index = dbc_strfindCToC(json, "object");
    ASSERT(index == 6 && dbc_strnequalCToC(json + index, "object", 6) == true, "Didn't find 'object'")
}

TEST(strtok) {
    const char* words = "A list of words";
    const char* checks[] = {
        "A", "list", "of", "words"
    };

    strtoken tok = dbc_strtokCToC(words, " ");
    size_t index = 0;

    do {
        ASSERT(dbc_strequalStrviewPtrToC((strview*)&tok, checks[index]) == true, "Didn't tokenize properly");
        tok = dbc_strtokNextC(" ", &tok);
    } while(tok.data && ++index < arraylen(checks));

    ASSERT(index == arraylen(checks) - 1, "Didn't tokenize all the words");

    const char* compound =
        "It is a truth universally acknowledged, that a single man in possession of a good fortune must be in want of a wife.\n"
        "However little known the feelings or views of such a man may be on his first entering a neighbourhood, this truth is so well fixed in the minds of the surrounding families, that he is considered as the rightful property of some one or other of their daughters.\n"
        "“My dear Mr. Bennet,” said his lady to him one day, “have you heard that Netherfield Park is let at last?”\n"
        "Mr. Bennet replied that he had not.";

    const char* checks2[] = {
        "It is a truth universally acknowledged, that a single man in possession of a good fortune must be in want of a wife.",
        "However little known the feelings or views of such a man may be on his first entering a neighbourhood, this truth is so well fixed in the minds of the surrounding families, that he is considered as the rightful property of some one or other of their daughters.",
        "“My dear Mr. Bennet,” said his lady to him one day, “have you heard that Netherfield Park is let at last?”",
        "Mr. Bennet replied that he had not."
    };

    tok = dbc_strtokCToC(compound, "\n");
    index = 0;

    do {
        ASSERT(dbc_strequalStrviewPtrToC((strview*)&tok, checks2[index]) == true, "Didn't tokenize properly");
        tok = dbc_strtokNextC("\n", &tok);
    } while(tok.data && ++index < arraylen(checks2));

    ASSERT(index == arraylen(checks2) - 1, "Didn't tokenize all the words");

}


ErrorCode mtsetup() {
    uint32_t seed = dbc_mersenneDefault(&mt);
    size_t a, b;
    rngTwoBufs(hb1, hb2, &a, &b, sizeof(hb1), sizeof(hb2));
    DBC_INFO("Seed: {uint32_t}", seed);

    return ERR_SUCCESS;
}


int main(int argc, char** argv) {
    dbc_init(argc, argv);

    DBC_SCRATCH_PUSH();

    #ifdef FIXED_SEED
    uint32_t seed = FIXED_SEED;
    dbc_mersenneSeed(&mt, seed);
    size_t a, b;
    rngTwoBufs(hb1, hb2, &a, &b, sizeof(hb1), sizeof(hb2));
    DBC_INFO("Seed: {uint32_t}", seed);
    dbc_runTests();
    #elif defined(SINGLE_TEST)
    mtsetup();
    dbc_runTests();
    #else
    dbc_runMultiTest(1000, mtsetup, NULL);
    #endif

    DBC_SCRATCH_POP();
    dbc_deinit();
    return 0;
}
