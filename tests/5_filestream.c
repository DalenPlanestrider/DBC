#include "dbc/file.h"

int main() {
    DBCOptFile file;

    char data[1024];
    defer(file = dbc_fileOpen("5_testfile.txt", "r", NULL), dbc_fileClose(&file)) {
        dbc_fileRead(&file, data, sizeof(data) - 1);
    }

    if (!dbc_strequalCToC(data, "The data for test 5\nshould match this string\nof characters.")) {
        return 1;
    }

    return 0;
}