#include "dbc/core/string.h"
#include "dbc/core/log.h"

const char* testName = NULL;

#define TEST(name) bool name() { testName = #name;
#define ASSERT(cond, msg, ...) if (!(cond)) { DBC_ERROR(msg __VA_OPT__(,) __VA_ARGS__); return false; }

TEST(whitespace)
    const char whitespaces[] = {
        ' ', '\t', '\r','\n'
    };

    bool whiteflags[arraylen(whitespaces)];

    for(size_t i = 0; i < arraylen(whitespaces); i++) {
        whiteflags[i] = dbc_isWhitespace(whitespaces[i]);
    }

    ASSERT(dbc_allBool(whiteflags), "Whitespace not counted as whitespace");


    const char random[] = {
        'a', '#', '!', '_', '7', '~'
    };

    bool randomFlags[arraylen(random)];

    for(size_t i = 0; i < arraylen(whitespaces); i++) {
        randomFlags[i] = dbc_isWhitespace(random[i]);
    }

    ASSERT(dbc_noneBool(randomFlags), "Non-whitespace counted as whitespace");

    return true;
}

TEST()

}


typedef bool (*Test)();

Test tests[] = {
};

int main(int argc, char** argv) {
    dbc_init(argc, argv);

    for(const auto& test : tests) {
        if (test()) {
            DBC_INFO("✅ {char*}", testName);
        }
        else {
            DBC_ERROR("❌ {char*}", testName);
        }
    }

    dbc_deinit();
    return 0;
}