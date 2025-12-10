#define DBC_INTERNAL
#include "dbc/experimental/c/compiler.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"

ErrorCode dbc_ccompilerInit(DBCCCompiler* comp, DBCCContext* nullable ctx) {
    ErrorCode code = ERR_SUCCESS;

    memset(comp, 0, sizeof(*comp));

    comp->a = ctx && ctx->alloc ? ctx->alloc : dbc_globalAllocator();
    comp->partialOutput = ctx ? ctx->givePartialTokens : false;

    if (ctx && ctx->outputAllocator) {
        if (!dbc_allocatorHasTrait(ctx->outputAllocator, DBC_ALLOCATOR_ARENA_FREE)) {
            DBC_ERROR("The DBCCContext passed into dbc_ccompilerInit must have its tokenAllocator field set to NULL, or an allocator with the trait DBC_ALLOCATOR_ARENA_FREE");
            return ERR_ALLOC_UNSUITABLE;
        }

        comp->outputAllocator = ctx->outputAllocator;
    }
    else {
        try(dbc_arenaAllocatorInit(&comp->tokenArena)) {
            return code;
        }

        comp->outputAllocator = (DBCAllocator*)&comp->tokenArena;
    }

    try(dbc_clexerInit(&comp->lexer, comp, ctx)) {
        return code;
    }

    try(dbc_cpreproInit(&comp->prepro, comp, ctx)) {
        dbc_clexerDeinit(&comp->lexer);
        return code;
    }

    try(dbc_cparInit(&comp->parser, comp, ctx)) {
        dbc_clexerDeinit(&comp->lexer);
        dbc_cpreproDeinit(&comp->prepro);
        return code;
    }


    static const strview includePaths[] = {
        dbc_static_sv(""), // Include a blank path to cause searching the CWD

        #if DBC_OS_LINUX
        dbc_static_sv("/usr/include/"),
        #endif
    };

    for(size_t i = 0; i < arraylen(includePaths); i++) {
        try(dbc_ccompilerAddIncludePath(comp, includePaths[i])) {
            return code;
        }
    }

    return code;
}

void dbc_ccompilerDeinit(DBCCCompiler* comp) {
    if (dbc_allocatorHasTrait(&comp->tokenArena, DBC_ALLOCATOR_INITIALIZED)) {
        dbc_allocatorDeinit(&comp->tokenArena);
    }

    __dbc_ccompilerClearPaths(comp);
    dbc_free(comp->a, comp->pathTable);
    dbc_free(comp->a, comp->pathStack);

    dbc_cpreproDeinit(&comp->prepro);
    dbc_clexerDeinit(&comp->lexer);
    memset(comp, 0, sizeof(*comp));
}


ErrorCode dbc_ccompilerAddIncludePath(DBCCCompiler* comp, strview path) {
    str* cpy = dbc_strdup(comp->a, path);
    if (!cpy) { return ERR_ALLOC_FAIL; }

    if (comp->includeCount >= comp->includeCap) {
        size_t tgt = comp->includeCap == 0 ? 10 : comp->includeCap * 2;
        void* newm = dbc_allocOrResize(
            comp->a,
            comp->includePaths,
            comp->includeCap * sizeof(*comp->includePaths),
            tgt * sizeof(*comp->includePaths)
        );

        if (!newm) { return ERR_ALLOC_FAIL; }
        comp->includePaths = newm;
        comp->includeCap = tgt;
    }

    comp->includePaths[comp->includeCount++] = cpy;
    return ERR_SUCCESS;
}


DBCOptCTokenArray dbc_ccompilerLexStream(DBCCCompiler* compiler, DBCOptStream* stream) {
    __dbc_ccompilerClearPathsIfFirst(compiler);
    __dbc_ccompilerPushIfFirst(compiler, dbc_sv("<User Input>"));
    return dbc_clexStream(&compiler->lexer, stream);
}

DBCOptCTokenArray dbc_ccompilerLexSource(DBCCCompiler* compiler, strview source) {
    DBCOptSStream stream = dbc_sstreamFromStrviewPtr(&source);

    __dbc_ccompilerClearPathsIfFirst(compiler);
    __dbc_ccompilerPushIfFirst(compiler, dbc_sv("<User Input>"));
    return dbc_ccompilerLexStream(compiler, (DBCOptStream*)&stream);
}

DBCOptCTokenArray dbc_ccompilerLexFile(DBCCCompiler* compiler, strview path) {
    if (!dbc_fileExists(path)) {
        return (DBCOptCTokenArray){ .code = ERR_FILE_NOT_FOUND };
    }

    DBCOptCTokenArray res = {0};

    __dbc_ccompilerClearPathsIfFirst(compiler);
    __dbc_ccompilerPushPath(compiler, path);

    DBCOptFile f;
    defer(f = dbc_fileOpen(path, "r", NULL), dbc_fileClose(&f)) {
        res = dbc_ccompilerLexStream(compiler, &f);
    }

    return res;
}

DBCOptCTokenArray dbc_ccompilerPreproStream(DBCCCompiler* compiler, DBCOptStream* stream) {
    __dbc_ccompilerClearPathsIfFirst(compiler);
    __dbc_ccompilerPushIfFirst(compiler, dbc_sv("<User Input>"));

    DBCOptCTokenArray oltokens = dbc_clexStream(&compiler->lexer, stream);
    if (!oltokens.valid) { return oltokens; }

    DBCCTokenArray ltoken = oltokens.value;

    DBCOptCTokenArray optokens = dbc_cpreproTokens(&compiler->prepro, &ltoken);
    dbc_ctokensDeinit(&ltoken);
    return optokens;
}

DBCOptCTokenArray dbc_ccompilerPreproSource(DBCCCompiler* compiler, strview source) {
    __dbc_ccompilerClearPathsIfFirst(compiler);
    __dbc_ccompilerPushIfFirst(compiler, dbc_sv("<User Input>"));

    DBCOptSStream stream = dbc_sstreamFromStrviewPtr(&source);
    return dbc_ccompilerPreproStream(compiler, (DBCOptStream*)&stream);
}

DBCOptCTokenArray dbc_ccompilerPreproFile(DBCCCompiler* compiler, strview path) {
    if (!dbc_fileExists(path)) {
        return (DBCOptCTokenArray){ .code = ERR_FILE_NOT_FOUND };
    }

    DBCOptCTokenArray res = {0};

    __dbc_ccompilerClearPathsIfFirst(compiler);
    __dbc_ccompilerPushPath(compiler, path);

    DBCOptFile f;
    defer(f = dbc_fileOpen(path, "r", NULL), dbc_fileClose(&f)) {
        res = dbc_ccompilerPreproStream(compiler, &f);
    }

    return res;
}


DBCOptCASTNode dbc_ccompilerParseStream(DBCCCompiler* compiler, DBCOptStream* stream) {
    DBCOptCTokenArray optokens = dbc_ccompilerPreproStream(compiler, stream);
    if (!optokens.valid) {
        dbc_ctokensDeinit(&optokens.value);
        return (DBCOptCASTNode){ .code = optokens.code };
    }

    DBCCTokenArray ptoken = optokens.value;

    DBCOptCASTNode onode = dbc_cparParseTokens(&compiler->parser, &ptoken);
    dbc_ctokensDeinit(&ptoken);
    return onode;
}

DBCOptCASTNode dbc_ccompilerParseSource(DBCCCompiler* compiler, strview source) {
    __dbc_ccompilerClearPathsIfFirst(compiler);
    __dbc_ccompilerPushIfFirst(compiler, dbc_sv("<User Input>"));

    DBCOptSStream stream = dbc_sstreamFromStrviewPtr(&source);
    return dbc_ccompilerParseStream(compiler, (DBCOptStream*)&stream);
}

DBCOptCASTNode dbc_ccompilerParseFile(DBCCCompiler* comp, strview path) {
    if (!dbc_fileExists(path)) {
        return (DBCOptCASTNode){ .code = ERR_FILE_NOT_FOUND };
    }

    DBCOptCASTNode res = {0};

    __dbc_ccompilerClearPathsIfFirst(comp);
    __dbc_ccompilerPushPath(comp, path);

    DBCOptFile f;
    defer(f = dbc_fileOpen(path, "r", NULL), dbc_fileClose(&f)) {
        res = dbc_ccompilerParseStream(comp, &f);
    }

    return res;
}

DBCOptCASTNode dbc_ccompilerParseTokens(DBCCCompiler* comp, const DBCCTokenArray* tokens) {
    return dbc_cparParseTokens(&comp->parser, tokens);
}

DBCOptCASTNode dbc_ccompilerParseText(DBCCCompiler* comp, strview text) {
    DBCOptSStream sstream = dbc_sstreamFromStrviewPtr(&text);
    return dbc_ccompilerParseStream(comp, (DBCOptStream*)&sstream);
}

DBCOptCTokenArray dbc_ccompilerPreproTokens(DBCCCompiler* compiler, const DBCCTokenArray* tokens) {
    __dbc_ccompilerClearPathsIfFirst(compiler);
    __dbc_ccompilerPushIfFirst(compiler, dbc_sv("<User Input>"));

    return dbc_cpreproTokens(&compiler->prepro, tokens);
}

uint32_t __dbc_ccompilerCurrentPathID(DBCCCompiler* comp) {
    return comp->pathStackCount == 0 ? 0 : comp->pathStack[comp->pathStackCount - 1];
}

strview __dbc_ccompilerCurrentPath(DBCCCompiler* comp) {
    uint32_t id = __dbc_ccompilerCurrentPathID(comp);
    if (id == 0) { return (strview){0}; }
    return dbc_strviewFrom(comp->pathTable[id - 1]);
}

void __dbc_ccompilerClearPaths(DBCCCompiler* comp) {
    for(size_t i = 0; i < comp->pathCount; i++) {
        dbc_free(comp->pathTable[i]->allocator, comp->pathTable[i]);
    }

    comp->pathCount = 0;
    comp->pathStackCount = 0;
}

uint32_t __dbc_ccompilerPushPath(DBCCCompiler* comp, strview path) {
    if (comp->pathCount >= comp->pathCap) {
        size_t tgt = comp->pathCap == 0 ? 10 : comp->pathCap * 2;
        void* newm = dbc_allocOrResize(
            comp->a,
            comp->pathTable,
            comp->pathCap * sizeof(*comp->pathTable),
            tgt * sizeof(*comp->pathTable)
        );

        if (!newm) { return 0; }

        comp->pathTable = newm;
        comp->pathCap = tgt;
    }

    if (comp->pathStackCount >= comp->pathStackCap) {
        size_t tgt = comp->pathStackCap == 0 ? 10 : comp->pathStackCap * 2;
        void* newm = dbc_allocOrResize(
            comp->a,
            comp->pathStack,
            comp->pathStackCap * sizeof(*comp->pathStack),
            tgt * sizeof(*comp->pathStack)
        );

        if (!newm) { return 0; }

        comp->pathStack = newm;
        comp->pathStackCap = tgt;
    }

    str* cpy = dbc_strdup(comp->a, path);
    if (!cpy) { return 0; }

    uint32_t id = comp->pathCount + 1;
    comp->pathTable[comp->pathCount++] = cpy;

    comp->pathStack[comp->pathStackCount++] = id;
    return __dbc_ccompilerCurrentPathID(comp);
}

strview __dbc_ccompilerPathFor(DBCCCompiler* comp, uint32_t id) {
    return id == 0 ? (strview){0} : dbc_strviewFrom(comp->pathTable[id - 1]);
}

void __dbc_ccompilerPushIfFirst(DBCCCompiler* comp, strview path) {
    if (comp->pathStackCount > 0) {
        return;
    }

    __dbc_ccompilerPushPath(comp, path);
}

void __dbc_ccompilerClearPathsIfFirst(DBCCCompiler* comp) {
    if (comp->pathStackCount > 0) {
        return;
    }

    __dbc_ccompilerClearPaths(comp);
}

DBCCError* __dbc_ccompilerMakeError(DBCCCompiler* comp, DBCCErrorStage stage, strview errmsg) {
    if (comp->errCount >= comp->errCap) {
        size_t tgt = comp->errCap == 0 ? 10 : comp->errCap * 2;
        void* newm = dbc_allocOrResize(
            comp->a,
            comp->errors,
            comp->errCap* sizeof(*comp->errors),
            tgt * sizeof(*comp->errors)
        );

        if (!newm) { return NULL; }

        comp->errors = newm;
        comp->errCap = tgt;
    }

    DBCCError* err = &comp->errors[comp->errCount++];
    err->stage = stage;
    err->message = dbc_strdup(comp->a, errmsg);

    return err;
}
