#include <dbc/util/entrypoint.h>
#include <dbc/window/window.h>
#include <dbc/system/file.h>
#include <dbc/math/rng.h>
#include <dbc/math/hash.h>
#include <dbc/render/resource.h>

ErrorCode testWindow() {
     DBCOptWindowSystem owsys = dbc_windowSystemCreate(NULL, NULL);
    if (!owsys.valid) {
        return owsys.code;
    }

    DBCWindowSystem* sys = owsys.system;

    DBCOptWindow owin = dbc_windowCreate(sys, NULL);
    if (!owin.valid) {
        return owin.code;
    }

    DBCWindow* win = owin.window;

    for (size_t i = 0; i < 10000; i++) {
        dbc_windowPoll(win);
    }

    dbc_windowDestroy(win);
    dbc_windowSystemDestroy(sys);

    return ERR_SUCCESS;
}

ErrorCode testFiles() {
    DBCOptFile f;
    strview v = dbc_sv("This is a long piece of text!");

    strbuf buf = dbc_strbufStack(1024);

    DBCSpecialDirContext ctx = {
        .appName = dbc_static_sv("testapp"),
        .createIfNotExist = false
    };

    dbc_specialDir(DBC_SPECIALDIR_CWD, NULL, &buf);
    DBC_INFO("CWD: {strbuf*}", &buf);
    dbc_specialDir(DBC_SPECIALDIR_EXECUTABLE_DIR, NULL, &buf);
    DBC_INFO("EXE: {strbuf*}", &buf);
    dbc_specialDir(DBC_SPECIALDIR_APPDATA, &ctx, &buf);
    DBC_INFO("APPDATA: {strbuf*}", &buf);
    dbc_specialDir(DBC_SPECIALDIR_TEMPDIR, NULL, &buf);
    DBC_INFO("TEMP: {strbuf*}", &buf);
    dbc_specialDir(DBC_SPECIALDIR_USER_FOLDER, NULL, &buf);
    DBC_INFO("USER: {strbuf*}", &buf);

    defer(f = dbc_fileOpen(dbc_sv("test.txt"), "wc", NULL), dbc_fileClose(&f)) {
        dbc_fileWrite(&f, v.data, v.len);
    }

    defer(f = dbc_fileOpen(dbc_sv("test.txt"), "r", NULL), dbc_fileClose(&f)) {
        char buffer[512] = {0};
        dbc_fileRead(&f, buffer, sizeof(buffer));

        DBC_ASSERT(dbc_strequal(v, buffer), "Text got mangled");
    }

    ErrorCode code;

    DBCDirIter* iter = NULL;
    try(dbc_dirIter(dbc_sv("/"), &iter, NULL)) {
        DBC_ASSERT(iter != NULL, "Failed to iterate directory: {code}", code);
    }

    DBCDirEntry entry = {0};
    do {
        try(dbc_dirNext(iter, &entry)) {
            DBC_ERROR("Failed to iterate directory: {code}", code);
            break;
        }

        if (entry.type != DBC_DIRENT_END) {
            DBC_INFO("Entry: {char*}", entry.name);
        }
    } while (entry.type != DBC_DIRENT_END);

    dbc_dirClose(iter);

    return ERR_SUCCESS;
}


uint64_t hash(DBCResource* rsrc) {
    #define strat 5

    #if strat == 1
    uint64_t hash = rsrc->id | (((uint64_t)rsrc->generation) << 32);
    hash ^= rsrc->type;
    return hash;
    #elif strat == 2
    return xx64(rsrc, sizeof(*rsrc));
    #elif strat == 3
    uint64_t hash = 0xcbf29ce484222325ULL; // FNV offset basis

    // Mix in the ID with multiplication and bit rotation
    hash ^= rsrc->id;
    hash *= 0x100000001b3ULL; // FNV prime
    hash = (hash << 13) | (hash >> 51); // Rotate left by 13

    // Mix in the generation
    hash ^= rsrc->generation;
    hash *= 0x100000001b3ULL;
    hash = (hash << 17) | (hash >> 47); // Rotate left by 17

    // Mix in the type
    hash ^= rsrc->type;
    hash *= 0x100000001b3ULL;

    return hash;
    #elif strat == 4
    // MurmurHash3 inspired approach
    uint64_t h1 = 0x87c37b91114253d5ULL; // Seed
    uint64_t h2 = 0x4cf5ad432745937fULL; // Another seed

    // Create a 64-bit value from id and generation
    uint64_t k1 = rsrc->id | (((uint64_t)rsrc->generation) << 32);

    // Mix
    k1 *= h1;
    k1 = (k1 << 31) | (k1 >> 33); // Rotate
    k1 *= h2;

    // Mix in type
    h1 ^= rsrc->type;
    h1 *= 0x85ebca77ULL;

    // Final mix
    h1 ^= h1 >> 33;
    h1 *= 0x9e3779b1ULL;
    h1 ^= h1 >> 33;

    return h1;
    #elif strat == 5
    uint64_t a = (uint64_t)rsrc->id;
    uint64_t b = (uint64_t)rsrc->generation;
    uint64_t c = (uint64_t)rsrc->type;

    // Prime multipliers to break up patterns
    a *= 12582917ULL;
    b *= 4256249ULL;
    c *= 741457ULL;

    // Bit mixing
    a = (a ^ (a >> 30)) * 0xbf58476d1ce4e5b9ULL;
    b = (b ^ (b >> 27)) * 0x94d049bb133111ebULL;
    c = (c ^ (c >> 31)) * 0xd6e8feb86659fd93ULL;

    // Final mix
    return a ^ b ^ c;
    #endif

    #undef strat
}


DBCResource randomResource(DBCMersenne* mt) {
    DBCResource rsrc = {0};
    rsrc.id = dbc_mersenneu32(mt);
    rsrc.generation = dbc_mersenneu32(mt);
    rsrc.type = (uint8_t)dbc_mersenneu32(mt);
    return rsrc;
}

DBCResource sequentialResource(size_t index, DBCMersenne* mt) {
    DBCResource rsrc = {0};
    rsrc.id = index % UINT16_MAX;
    rsrc.generation = index / UINT16_MAX;
    rsrc.type = (uint8_t)dbc_mersenneu32(mt);
    return rsrc;
}

ErrorCode testCollisions() {
    static const double loadFactor = 0.7;
    static const size_t amount = 100000000;
    static const size_t samples = amount * loadFactor;
    uint64_t* area = dbc_alloc(dbc_globalAllocator(), amount * sizeof(uint64_t));
    DBCMersenne mt;
    dbc_mersenneDefault(&mt);

    if (!area) {
        return ERR_ALLOC_FAIL;
    }

    memset(area, 0, amount * sizeof(uint64_t));

    size_t collisions = 0;

    Timestamp start = dbc_timestamp();

    for (size_t i = 0; i < samples; i++) {
        #if 0
        DBCResource rsrc = sequentialResource(i, &mt);
        #else
        DBCResource rsrc = randomResource(&mt);
        #endif

        uint64_t index = hash(&rsrc) % amount;

        if (area[index]) {
            collisions++;
        }

        area[index]++;
    }

    Timestamp end = dbc_timestamp();
    Duration duration = end - start;

    double collisionRate = (double)collisions / (double)samples;
    size_t expectedCollisions = (size_t)(0.36 * samples);

    DBC_INFO("Collisions: {size_t}", collisions);
    DBC_INFO("Theoretical optimal collisions: {size_t}", expectedCollisions);
    DBC_INFO("Collision rate: {double}", collisionRate);
    DBC_INFO("Duration: {double}s", (double)duration / DBC_NS_PER_SECOND);

    dbc_free(dbc_globalAllocator(), area);
    return ERR_SUCCESS;
}

ErrorCode dbc_main(int argc, const char* const * argv) {
    return testFiles();
}
