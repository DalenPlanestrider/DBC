#include "dbc/include/dbc/util/build.h"

#define assert(x, msg) if (!(x)) { printf("Build failed: %s\nError: %s\n", msg, getError()); exit(1); }

char pathbuf[PATH_MAX] = {0};

int main(int argc, char** argv) {
    Target dbc = target("dbc", TGT_STATIC);

    for(size_t i = 0; i < argc; i++) {
        if (strcmp(argv[i], "-root") == 0) {
            assert(i != argc - 1, "-root must be followed by a path");
            strncpy(pathbuf, argv[++i], sizeof(pathbuf) - 1);
            assert(setRoot(&dbc, pathbuf), "Failed to set root path");
        }
        else {
            error("Unrecognized CLI argument: %s", argv[i]);
            assert(false, "Unrecognized CLI argument");
        }
    }

    if (pathbuf[0] == '\0') {
        assert(getCWD(pathbuf, sizeof(pathbuf) - 1), "Failed to get CWD, and no -root parameter provided");
        assert(setRoot(&dbc, pathbuf), "Failed to set root path");
    }

    assert(addIncludePath(&dbc, "dbc/include"), "Failed to add include path");

    // Add source files, detect system headers/libs

    assert(build(&dbc), "Build failed");

    return 0;
}