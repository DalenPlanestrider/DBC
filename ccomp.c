#include <dbc/experimental/c/clanguage.h>
#include <dbc/system/file.h>
#include <dbc/util/entrypoint.h>
#include <dbc/core/log.h>

ErrorCode dbc_main(int argc, const char* const* argv) {
    ErrorCode code;

    DBCCContext ctx = {
        .preprocessor = {
            .includesAsComments = false,
            .keepDocComments = true,
        },
        .givePartialTokens = true,
    };

    DBCCCompiler compiler = {0};
    if ((code = dbc_ccompilerInit(&compiler, &ctx))) { return code; }

    if ((code = dbc_ccompilerAddIncludePath(&compiler, dbc_svlit("/home/dalen/git/personal/dbc/data/csource")))) {
        return code;
    }

    if ((code = dbc_ccompilerAddIncludePath(&compiler, dbc_svlit("/home/dalen/git/personal/dbc/dbc/include")))) {
        return code;
    }

    DBCOptCASTNode oast = dbc_ccompilerParseFile(&compiler, dbc_svlit("../data/csource/basicdef.h"));
    if (!oast.valid) {
        return oast.code;
    }

    dbc_castPrint(&compiler.parser, oast.value);

    dbc_ccompilerDeinit(&compiler);
    return ERR_SUCCESS;
}
/*

ErrorCode dbc_main(int argc, const char* const* argv) {
    ErrorCode code;
    //DBCArena arena;
    //if ((code = dbc_arenaAllocatorInit(&arena))) { return code; }

    DBCCContext ctx = {
        //.alloc = (DBCAllocator*)&arena,
        .preprocessor = {
            .includesAsComments = false,
            .keepComments = false,
        },
        .givePartialTokens = true,
    };

    DBCCCompiler compiler = {0};
    if ((code = dbc_ccompilerInit(&compiler, &ctx))) { return code; }

    if ((code = dbc_ccompilerAddIncludePath(&compiler, dbc_svlit("/home/dalen/git/personal/dbc/data/csource")))) {
        return code;
    }

    if ((code = dbc_ccompilerAddIncludePath(&compiler, dbc_svlit("/home/dalen/git/personal/dbc/dbc/include")))) {
        return code;
    }

    DBCOptCTokenArray otok = dbc_ccompilerPreproFile(&compiler, dbc_svlit("/usr/include/stdio.h"));
    //DBCOptCTokenArray otok = dbc_ccompilerPreproFile(&compiler, dbc_svlit("../data/csource/problems.h"));
    if (!otok.valid) {

        if (ctx.givePartialTokens) {
            dbc_ctokensPrint(&otok.value);

            DBCOptFile f;
            defer(f = dbc_fileOpen("../data/csource/output.c", "wtc", NULL), dbc_fileClose(&f)) {
                dbc_ctokensSerialize(&otok.value, &f);
            }

            dbc_ctokensDeinit(&otok.value);
        }

        for(size_t i = 0; i < compiler.errCount; i++) {
            DBCCError* error = &compiler.errors[i];

            const char* pre;

            switch(error->stage) {
                case DBC_CERR_LEX: pre = "Lexer reports:"; break;
                case DBC_CERR_PRE: pre = "Preprocessor reports:"; break;
                default: pre = "Unknown stage:"; break;
            }

            if (error->message && error->file.data) {
                DBC_ERROR(
                    "{char*}\n\t{str*}\n\t{strview}:{size_t}:{size_t}",
                    pre,
                    error->message,
                    error->file,
                    error->line,
                    error->col
                );
            }
            else if (error->message) {
                DBC_ERROR(
                    "{char*}\n\t{str*}\n\tCol: {size_t}\n\tLine: {size_t}",
                    pre,
                    error->message,
                    error->line,
                    error->col
                );
            }
        }


        dbc_ccompilerDeinit(&compiler);
        return otok.code;
    }

    DBCCTokenArray tokens = otok.value;
    dbc_ctokensPrint(&tokens);

    DBCOptFile f;
    defer(f = dbc_fileOpen("../data/csource/output.c", "wtc", NULL), dbc_fileClose(&f)) {
        dbc_ctokensSerialize(&tokens, &f);
    }

    dbc_ctokensDeinit(&tokens);
    dbc_ccompilerDeinit(&compiler);
    return ERR_SUCCESS;
}
*/