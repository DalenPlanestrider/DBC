#include "dbc/experimental/argparse.h"
#include "dbc/core/log.h"
#include "dbc/math/math.h"
#include "dbc/system/os.h"

CPPGUARD

static ErrorCode __dbc_argsAddArgImpl(
    DBCArgs* args, 
    const char* name, 
    DBCArgType type, 
    const char* nullable defaultString, 
    bool defaultBool,
    const char* nullable helpText
) {

    PARAM_CHECK(args && name && name[0] != '\0' && type != ARG_NONE,
        return ERR_ILLEGAL_PARAMS;
    )

    // Flags must be exactly one char long
    size_t namelen = dbc_strlenC(name);
    if (type == ARG_FLAG && namelen > 1) { return ERR_ILLEGAL_PARAMS; }

    // Don't allow overriding -h
    if (dbc_strequalCToC(name, "h") && (type == ARG_PARAMETRIC_UNSPACED || type == ARG_FLAG)) {
        return ERR_NOT_ALLOWED;
    }

    // Dont allow overriding --help
    if (dbc_strequalCToC(name, "help") && type == ARG_PARAMETRIC_SPACED) {
        return ERR_NOT_ALLOWED;
    }

    // Ensure parametric unspaced parameters don't shadow any existing parameters
    for(size_t i = 0; i < args->expected.argCount; i++) {
        if (args->expected.args[i].type == ARG_PARAMETRIC_UNSPACED &&
            dbc_strnequalStrviewPtrToC(&args->expected.args[i].name, name, args->expected.args[i].name.len)
        ) {
            return ERR_AMBIGUOUS;
        } 
    }



    if (args->expected.argCap == 0) {
        if (!args->alloc) { return ERR_INSUFFICIENT_SPACE; }

        DBCArg* newArgs = dbc_alloc(args->alloc, 10 * sizeof(DBCArg));
        if (!newArgs) { return ERR_ALLOC_FAIL; }

        args->expected.args = newArgs;
        args->expected.argCap = 10;
    }
    else if (args->expected.argCount >= args->expected.argCap - 1) {
        if (!args->alloc) { return ERR_INSUFFICIENT_SPACE; }

        size_t newSize = args->argCap * 2;
        DBCArg* newArgs = dbc_realloc(args->alloc, args->expected.args, newSize * sizeof(DBCArg));
        if (!newArgs) { return ERR_ALLOC_FAIL; }

        args->expected.argCap = newSize;
        args->expected.args = newArgs;
    }

    args->expected.args[args->expected.argCount] = (DBCArg){
        .name = dbc_strviewFromC(name),
        .defaultString = dbc_strviewFromC(defaultString),
        .defaultBool = defaultBool,
        .helpText = dbc_strviewFromC(helpText),
        .value = dbc_strviewFromC(NULL),
        .type = type
    };

    args->expected.argCount++;

    return ERR_SUCCESS;
}


ErrorCode dbc_argsAddArg(DBCArgs* args, const char* name, bool spaced, const char* nullable defaultString, const char* nullable helpText) {
    return __dbc_argsAddArgImpl(
        args,
        name,
        spaced ? ARG_PARAMETRIC_SPACED : ARG_PARAMETRIC_UNSPACED,
        defaultString,
        false,
        helpText
    );
}

ErrorCode dbc_argsAddFlag(DBCArgs* args, char name, bool defaultValue, const char* nullable helpText) {
    char namebuf[2] = {0};
    namebuf[0] = name;

    return __dbc_argsAddArgImpl(
        args,
        namebuf,
        ARG_FLAG,
        NULL,
        defaultValue,
        helpText 
    );
}

ErrorCode dbc_argsAddParam(DBCArgs* args, const char* name) {
    PARAM_CHECK(args,
        return ERR_ILLEGAL_PARAMS;
    )

     if (args->expected.paramCap == 0) {
        if (!args->alloc) { return ERR_INSUFFICIENT_SPACE; }

        strview* newParams = dbc_alloc(args->alloc, 10 * sizeof(strview));
        if (!newParams) { return ERR_ALLOC_FAIL; }

        args->expected.params = newParams;
        args->expected.paramCap = 10;
    }
    else if (args->expected.paramCount >= args->expected.paramCap - 1) {
        if (!args->alloc) { return ERR_INSUFFICIENT_SPACE; }

        size_t newSize = args->paramCap * 2;
        strview* newParams = dbc_realloc(args->alloc, args->expected.params, newSize * sizeof(strview));
        if (!newParams) { return ERR_ALLOC_FAIL; }

        args->expected.paramCap = newSize;
        args->expected.params = newParams;
    }

    args->expected.params[args->expected.paramCount] = dbc_strviewFromC(name);
    args->expected.paramCount++;

    return ERR_SUCCESS;
}

void dbc_argsAddFlex(DBCArgs* args) {
    args->expected.flex = true;
}

ErrorCode dbc_argsParse(DBCArgs* args, int argc, char** argv) {
    bool requestedHelp = false;

    if (args->argCount > 0 || args->paramCount == 0) {
        args->argCount = 0;
        args->paramCount = 0;
    }

    for(int i = 1; i < argc; i++) {
        const char* arg = argv[i];

        if (args->argCap == 0) {
            if (!args->alloc) { return ERR_INSUFFICIENT_SPACE; }
            
            size_t newSize = 10;
            DBCArg* newArgs = dbc_alloc(args->alloc, newSize * sizeof(DBCArg));
            if (!newArgs) { return ERR_ALLOC_FAIL; }

            args->args = newArgs;
            args->argCap = newSize;

        }
        else if (args->argCount >= args->argCap - 1) {
            if (!args->alloc) { return ERR_INSUFFICIENT_SPACE; }
            
            size_t newSize = args->argCap * 2;
            DBCArg* newArgs = dbc_realloc(args->alloc, args->args, newSize * sizeof(DBCArg));
            if (!newArgs) { return ERR_ALLOC_FAIL; }

            args->args = newArgs;
            args->argCap = newSize;
        }

        if (args->paramCap == 0) {
            if (!args->alloc) { return ERR_INSUFFICIENT_SPACE; }
            
            size_t newSize = 10;
            strview* newParams = dbc_alloc(args->alloc, newSize * sizeof(strview));
            if (!newParams) { return ERR_ALLOC_FAIL; }

            args->params = newParams;
            args->paramCap = newSize;

        }
        else if (args->paramCount >= args->paramCap - 1) {
            if (!args->alloc) { return ERR_INSUFFICIENT_SPACE; }
            
            size_t newSize = args->paramCap * 2;
            strview* newParams = dbc_realloc(args->alloc, args->params, newSize * sizeof(strview));
            if (!newParams) { return ERR_ALLOC_FAIL; }

            args->params = newParams;
            args->paramCap = newSize;
        }




        if (arg[0] == '-' && arg[1] != '-') { // could be a flag pack, or a regular arg
            const char* argname = arg + 1;
            bool found = false;

            if (dbc_strequalCToC(argname, "h")) {
                requestedHelp = true;
                break;
            }
            
            for(size_t j = 0; j < args->expected.argCount; j++) {
                switch(args->expected.args[j].type) {
                    case ARG_PARAMETRIC_SPACED:
                        if (dbc_strequalStrviewPtrToC(&args->expected.args[j].name, argname)) {
                            if (i == argc - 1) {
                                DBC_ERROR("Argument {char*} requires an input value. See -h or --help", argname);
                                return ERR_PARSE_FAIL;
                            }

                            found = true;
                            args->args[args->argCount] = args->expected.args[j];
                            args->args[args->argCount].value = dbc_strviewFromC(argv[i + 1]);
                            i++;
                            args->argCount++;
                        }
                        break;
                    case ARG_PARAMETRIC_UNSPACED:
                        if (dbc_strnequalStrviewPtrToC(&args->expected.args[j].name, argname, args->expected.args[j].name.len)) {
                            const char* argval = argname + args->expected.args[j].name.len;

                            if (argval[0] == '\0') {
                                DBC_ERROR("Argument {char*} requires an input value. See -h or --help", argname);
                                return ERR_PARSE_FAIL;
                            }

                            found = true;
                            args->args[args->argCount] = args->expected.args[j];
                            args->args[args->argCount].value = dbc_strviewFromC(argval);
                            args->argCount++;
                            
                        }
                        break;
                    case ARG_FLAG:
                        if (argname[0] == args->expected.args[j].name.data[0]) {
                            size_t arglen = dbc_strlenC(argname);

                            bool matchedAll = true;

                            for(size_t k = 1; k < arglen; k++) {
                                char compChar = argname[k];
                                bool matches = false;

                                for(size_t l = 0; l < args->expected.argCount; l++) {
                                    if (args->expected.args[l].type == ARG_FLAG && args->expected.args[l].name.data[0] == compChar) {
                                        matches = true;
                                        break;
                                    }
                                }

                                if (!matches) {
                                    matchedAll = false;
                                }
                            }

                            if (!matchedAll) {
                                DBC_ERROR("Argument {char*} not recognized. See -h or --help", argname);
                            }

                            for(size_t k = 0; k < arglen; k++) {
                                for(size_t l = 0; l < args->expected.argCount; l++) {
                                    char compChar = argname[k];

                                    if (args->expected.args[l].type == ARG_FLAG && args->expected.args[l].name.data[0] == compChar) {
                                        args->args[args->argCount] = args->expected.args[j];
                                        args->argCount++;
                                    }
                                }
                            }
                        }
                        break;
                    case ARG_NONE:
                        return ERR_INVALID_STATE;
                }
            }
        }
        else if (arg[0] == '-' && arg[1] == '-') { // definitely a regular arg
            const char* argname = arg + 2;

            bool found = false;

            if (dbc_strequalCToC(argname, "help")) {
                requestedHelp = true;
                break;
            }

            for(size_t j = 0; j < args->expected.argCount; j++) {
                switch(args->expected.args[j].type) {
                    case ARG_PARAMETRIC_SPACED:
                        if (dbc_strequalStrviewPtrToC(&args->expected.args[j].name, argname)) {
                            if (i == argc - 1) {
                                DBC_ERROR("Argument {char*} requires an input value. See -h or --help", argname);
                                return ERR_PARSE_FAIL;
                            }

                            found = true;
                            args->args[args->argCount] = args->expected.args[j];
                            args->args[args->argCount].value = dbc_strviewFromC(argv[i + 1]);
                            i++;
                            args->argCount++;
                        }
                        break;
                    case ARG_PARAMETRIC_UNSPACED:
                    case ARG_FLAG:
                        continue;
                    case ARG_NONE:
                        return ERR_INVALID_STATE;
                }

                if (found) {
                    break;
                }
            }

            if (!found) {
                DBC_WARN("Argument ignored: {char*}", argname);
            }
        }
        else { // a param
            if (args->paramCap == 0) {
                if (!args->alloc) { return ERR_INSUFFICIENT_SPACE; }

                strview* views = dbc_alloc(args->alloc, 10 * sizeof(strview));
                if (!views) { return ERR_ALLOC_FAIL; }

                args->params = views;
                args->paramCap = 10;
            }
            else if (args->paramCount >= args->paramCap - 1) {
                if (!args->alloc) { return ERR_INSUFFICIENT_SPACE; }

                size_t newSize = 2 * args->paramCap;
                strview* newViews = dbc_realloc(args->alloc, args->params, newSize * sizeof(strview));
                if (!newViews) { return ERR_ALLOC_FAIL; }

                args->paramCap = newSize;
                args->params = newViews;
            }

            args->params[args->paramCount] = dbc_strviewFromC(arg);
            args->paramCount++;
        }
    }

    if (requestedHelp) {
        dbc_argsPrintHelp(args);
        if (!args->policy.noHelpExit) {
            exit(0);
        }

        return ERR_NOT_HANDLED;
    }

    return ERR_SUCCESS;
}

void dbc_argsPrintHelp(DBCArgs* args) {
    dbc_print("{strview} usage:", args->expected.progName);
    dbc_print("{strview} [FLAGS] [OPTIONS]!\\n", args->expected.progName);

    if (args->expected.paramCount > 0) {
        for(size_t i = 0; i < args->expected.paramCount; i++) {
            dbc_print(" [{strview}]!\\n", args->expected.params[i]);
        }
 
        if (args->expected.flex) {
            dbc_print(" [...]!\\n");
        }
    }
    else if (args->expected.flex) {
        dbc_print(" [...]!\\n");
    }
    
    dbc_print("");

    // --name [value = def]
    // 12    3456789ABC   D  
    // up to 13 extra chars on top of default stuff

    size_t longestName = 0;
    size_t longestValue = 0;
    static const size_t extraCharCount = 13;
    static const size_t spaceCount = 8;

    for(size_t i = 0; i < args->expected.argCount; i++) {
        DBCArg* arg = &args->expected.args[i];

        longestName = MAX(longestName, arg->name.len);
        longestValue = MAX(longestValue, arg->defaultString.len);
    }

    size_t targetIndex = longestName + longestValue + extraCharCount + spaceCount;


    bool any = false;

    for(size_t i = 0;i < args->expected.argCount; i++) {
        if (args->expected.args[i].type == ARG_FLAG) {
            any = true;
            break;
        }
    }

    if (any) {
        dbc_print("\nFlags:");

        for(size_t i = 0; i < args->expected.argCount; i++) {

            if (args->expected.args[i].type == ARG_FLAG) {
                
                dbc_print("-{strview}!\\n", args->expected.args[i].name);

                size_t printIndex = 1 + args->expected.args[i].name.len;

                for(size_t j = printIndex; j < targetIndex; j++) {
                    dbc_print(" !\\n");
                }
                
                dbc_print("{strview}", args->expected.args[i].helpText);
            }
        }

        any = false;
    }
    
    for(size_t i = 0; i < args->expected.argCount; i++) {
        if (args->expected.args[i].type != ARG_FLAG) {
            any = true;
            break;
        }
    }

    if (any) {
        dbc_print("\nOptions:");

        for(size_t i = 0; i < args->expected.argCount; i++) {
            if (args->expected.args[i].type != ARG_FLAG) {
                DBCArg* arg = &args->expected.args[i];
                size_t printIndex = 0;

                switch(args->expected.args[i].type) {
                    case ARG_PARAMETRIC_SPACED:
                        dbc_print("-{strview} [value!\\n", arg->name);

                        printIndex += 7;
                        printIndex += arg->name.len * 2;

                        if (arg->defaultString.len) {
                            dbc_print(" = {strview}]!\\n", arg->defaultString);
                            printIndex += 4;
                            printIndex += arg->defaultString.len;

                        }
                        else {
                            printIndex += 1;
                            dbc_print("]!\\n");
                        }

                        for(size_t j = printIndex; j < targetIndex; j++) {
                            dbc_print(" !\\n");
                        }
 
                        dbc_print("{strview}", arg->helpText);
                        break;
                    case ARG_PARAMETRIC_UNSPACED:
                        dbc_print("-{strview}[value!\\n", arg->name);

                        printIndex += 7;
                        printIndex += arg->name.len;

                        if (arg->defaultString.len) {
                            dbc_print(" = {strview}]!\\n", arg->defaultString);
                            printIndex += 4;
                            printIndex += arg->defaultString.len;

                        }
                        else {
                            printIndex += 1;
                            dbc_print("]!\\n");
                        }

                        for(size_t j = printIndex; j < targetIndex; j++) {
                            dbc_print(" !\\n");
                        }
 
                        dbc_print("{strview}", arg->helpText);                        
                        break;
                    default:
                        dbc_print("internal error");
                        break;
                }
            }
        }
    }

}

bool dbc_argsFlagVal(DBCArgs* args, char flagname) {
    PARAM_CHECK(args,
        return false;
    )

    char flag[2] = {0};
    flag[0] = flagname;

    bool defaultVal;
    bool found = false;

    for(size_t i = 0; i < args->expected.argCount; i++) {
        DBCArg* arg = &args->args[i];
        if (arg->type == ARG_FLAG && dbc_strequalStrviewPtrToC(&arg->name, flag)) {
            defaultVal = (bool)arg->defaultString.len;
            found = true;
            break;
        }
    }

    if (!found) { return false; }

    for(size_t i = 0; i < args->argCount; i++) {
        DBCArg* arg = &args->args[i];
        if (dbc_strequalStrviewPtrToC(&arg->name, flag)) {
            return !defaultVal;
        }
    }

    return defaultVal;
}

strview dbc_argsArgVal(DBCArgs* args, const char* name) {
    PARAM_CHECK(args && name,
        return (strview){0};
    )

    for(size_t i = 0; i < args->argCount; i++) {
        if (dbc_strequalStrviewPtrToC(&args->args[i].name, name)) {
            return args->args[i].value;
        }
    }

    for(size_t i = 0; i < args->expected.argCount; i++) {
        if (dbc_strequalStrviewPtrToC(&args->expected.args[i].name, name)) {
            return args->expected.args[i].defaultString;
        }
    }

    return (strview){0};
}

CPPEND