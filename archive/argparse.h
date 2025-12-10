#ifndef DBC_ARGPARSE_H
#define DBC_ARGPARSE_H

#include "dbc/core/string.h"

CPPGUARD

typedef enum DBCArgType {
    ARG_NONE,
    ARG_FLAG,
    ARG_PARAMETRIC_SPACED,
    ARG_PARAMETRIC_UNSPACED
} DBCArgType;

typedef struct DBCArg {
    DBCArgType type;
    strview name;
    strview defaultString;
    bool defaultBool;
    strview value;
    strview helpText;
} DBCArg;

typedef struct DBCArgs {
    DBCAllocator* alloc;

    struct {
        bool autoFail;
        bool noHelpExit;
    } policy;

    struct {
        strview progName;
        size_t argCount;
        size_t argCap;
        DBCArg* args;
        strview* params;
        size_t paramCap;
        size_t paramCount;
        bool flex;
    } expected;

    size_t argCount;
    size_t argCap;
    DBCArg* args;
    size_t paramCount;
    size_t paramCap;
    strview* params;
} DBCArgs;

#define dbc_argsStack(count, programName) (DBCArgs){ \
    .alloc = NULL, \
    .policy = { \
        .autoFail = false, \
        .noHelpExit = false \
    }, \
    .expected = { \
        .progName = dbc_strviewFromCstr(programName), \
        .argCap = count, \
        .args = (DBCArg[count]){0}, \
        .paramCap = count, \
        .params = (strview[count]){0} \
    }, \
    .argCap = count, \
    .args = (DBCArg[count]){0}, \
    .paramCap = count, \
    .params = (strview[count]){0} \
}

ErrorCode dbc_argsAddArg(DBCArgs* args, const char* name, bool spaced, const char* nullable defaultString, const char* nullable helpText);
ErrorCode dbc_argsAddFlag(DBCArgs* args, char name, bool defaultValue, const char* nullable helpText);

ErrorCode dbc_argsAddParam(DBCArgs* args, const char* name);
void dbc_argsAddFlex(DBCArgs* args);

ErrorCode dbc_argsParse(DBCArgs* args, int argc, char** argv);
void dbc_argsPrintHelp(DBCArgs* args);

bool dbc_argsFlagVal(DBCArgs* args, char flag);
strview dbc_argsArgVal(DBCArgs* args, const char* name);

CPPEND
#endif //DBC_ARGPARSE_H