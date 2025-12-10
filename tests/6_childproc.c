#include "dbc/os.h"
#include "dbc/string.h"

int main() {
    char buf[1024] = {0};

    const char* argv[] = { "hello world!", NULL };
    DBCOptProc proc = dbc_processSpawn("echo", argv, NULL);

    if (!proc.valid) {
        return 1;
    }

    int retcode = dbc_processReturnCode(&proc);

    if (retcode != 0) {
        return 2;
    }

    dbc_streamRead(&proc, buf, sizeof(buf) - 1);

    if (!dbc_strequalCToC(buf, "hello world!\n")) {
        return 3;
    }

    dbc_processClose(&proc);

    return 0;
}