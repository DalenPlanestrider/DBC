#include "dbc/argparse.h"
#include "dbc/log.h"

int test1() {
    ErrorCode code;

    DBCArgs args = dbc_argsStack(100, "test1");

    if ((code = dbc_argsAddFlag(&args, 'a', false, NULL))) {
        DBC_ERROR("Failed to add arg: {code}", code);
        return 1;
    }

    int argc = 1;
    char* argv[] = { "program" };

    if ((code = dbc_argsParse(&args, argc, argv))) {
        DBC_ERROR("Failed to add parse args: {code}", code);
        return 2;
    }

    bool value = dbc_argsFlagVal(&args, 'a');

    if (value) {
        return 3;
    }

    return 0;
}

int test2() {
    ErrorCode code;

    DBCArgs args = dbc_argsStack(100, "test2");

    if ((code = dbc_argsAddFlag(&args, 'a', false, NULL))) {
        DBC_ERROR("Failed to add arg: {code}", code);
        return 4;
    }

    int argc = 2;
    char* argv[] = { "program", "-a" };

    if ((code = dbc_argsParse(&args, argc, argv))) {
        DBC_ERROR("Failed to add parse args: {code}", code);
        return 5;
    }

    bool value = dbc_argsFlagVal(&args, 'a');

    if (!value) {
        return 6;
    }

    return 0;
}





int main() {
    /*
    DBCArgs args = dbc_argsStack(100, "test");
    dbc_argsAddFlag(&args, 'a', true, "This is the a option");
    dbc_argsAddFlag(&args, 'b', true, "This is the b option");

    dbc_argsAddArg(&args, "I", false, NULL, "Include path");
    dbc_argsAddArg(&args, "o", true, "a.out", "Where to output the finished product");

    dbc_argsAddParam(&args, "source file");
    dbc_argsAddFlex(&args);
    dbc_argsPrintHelp(&args);
    */

    int code = 0;

    if ((code = test1())) { return code; }
    if ((code = test2())) { return code; }

    return 0;
}