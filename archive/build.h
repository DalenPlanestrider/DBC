#ifndef DBC_BUILD_H
#define DBC_BUILD_H

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <stdarg.h>

// Controllable defines:
/*
 * CCOMPILER - Path to the C compiler. A string or call that returns a string
 * CPPCOMPILER - Path to the C++ compiler. A string or call that returns a string
 * OS - an enum value that selects the operating system
 */

#ifdef PATH_MAX
#undef PATH_MAX
#endif

#define OS_LINUX 1
#define OS_WINDOWS 2
#define OS_BSD 3
#define OS_MACOS 4

#ifndef OS
    #if __linux__
        #define OS OS_LINUX
        #include <unistd.h>
        #include <dirent.h>
        #define PATHSEP '/'
    #elif __WIN32
        #define OS OS_WINDOWS
        #include <windows.h>
        #define PATHSEP '\\'
    #else
        #error "Unable to detect OS"
    #endif
#endif


// MAKE DAMN SURE
#define PATH_MAX 16384

#define MAX_ERR 8192

static char __ccompiler[PATH_MAX] = {0};
static char __cppcompiler[PATH_MAX] = {0};

static char __errbuff[MAX_ERR] = {0};

static const char* getError() { return __errbuff[0] ? __errbuff : "No error"; }

static void error(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vsnprintf(__errbuff, MAX_ERR - 1, fmt, args);
    va_end(args);
}

static inline bool pathJoin(char* dest, const char* start, const char* component, size_t max) {
    bool endSep = false;

    while(*start && max) {
        char c = *start++;

        #if OS == OS_WINDOWS
        if (c == '/') { c = '\\'; }
        #endif

        *dest++ = c;
        max--;

        if (!*start) {
            if (start[-1] == PATHSEP) { endSep = true; }
        }
    }

    if (!endSep && component[0] != PATHSEP && max) { *dest++ = PATHSEP; }

    while(*component && max) {
        char c = *start++;

        #if OS == OS_WINDOWS
        if (c == '/') { c = '\\'; }
        #endif

        *dest++ = c;
        max--;
    }

    return true;
}

static inline bool findExecutable(char* dest, const char* name, size_t max) {
#if OS == OS_WINDOWS

#else
    // Unix-like systems
    const char* pathvar = getenv("PATH");
    char* path = strdup(pathvar);
    char* dir = strtok(path, ":");
    while (dir) {
        snprintf(dest, max, "%s/%s", dir, name);
        if (access(dest, X_OK) == 0) {
            free(path);
            return true;
        }
        dir = strtok(NULL, ":");
    }
    free(path);
    error("Could not find executable '%s' in PATH", name);
    return false;
#endif
}

static inline bool findCCompiler() {
#ifdef CCOMPILER
    char* end = stpncpy(__ccompiler, CCOMPILER, PATH_MAX - 1);
    *end = '\0';
#else
    if (findExecutable(__ccompiler, "clang", PATH_MAX - 1)) {
        return true;
    }

    if (findExecutable(__ccompiler, "gcc", PATH_MAX - 1)) {
        return true;
    }

    error("Unable to locate C compiler");
    return false;
#endif
}

static inline bool findCPPCompiler() {
#ifdef CPPCOMPILER
    char* end = stpncpy(__cppcompiler, CPPCOMPILER, PATH_MAX - 1);
    *end = '\0';
#else
    if (findExecutable(__ccompiler, "clang++", PATH_MAX - 1)) {
        return true;
    }

    if (findExecutable(__ccompiler, "g++", PATH_MAX - 1)) {
        return true;
    }

    error("Unable to locate C compiler");
    return false;
#endif
}

static inline bool getCWD(char* dest, size_t max) {
#if OS == OS_WINDOWS
    if (!_getcwd(dest, max)) {
#else
    if (!getcwd(dest, max)) {
#endif
        error("Failed to get current working directory");
        return false;
    }
    return true;
}

typedef struct {
    char* name;
    bool value;
} ConfValue;

typedef struct {
    char* path;
} File;

typedef enum {
    TGT_NONE,
    TGT_EXE,
    TGT_SHARED,
    TGT_STATIC
} TargetType;

typedef enum {
    BUILD_NONE,
    BUILD_DEBUG,
    BUILD_RELEASE,
    BUILD_RELWITHDEB,
} BuildType;

struct Target;
typedef struct Target Target;

struct Target {
    char name[128];
    TargetType type;
    BuildType buildType;
    char* root;
    char* binaryDir;

    ConfValue* confs;
    size_t confCount, confCap;

    File* files;
    size_t fileCount, fileCap;

    char** includePaths;
    size_t incPathCount, incPathCap;

    char** ccompFlags;
    size_t ccompFlagCount, ccompFlagCap;

    char** cppcompFlags;
    size_t cppcompFlagCount, cppcompFlagCap;

    char** linkerFlags;
    size_t linkerFlagCount, linkerFlagCap;

    bool (**prebuildOps)(Target* self);
    size_t preOpCount, preOpCap;

    bool (**postbuildOps)(Target* self);
    size_t postOpCount, PostOpCap;
};

static inline Target target(const char* name, TargetType type) {
    Target tgt = {0};
    strncpy(tgt.name, name, sizeof(tgt.name));
    tgt.type = type;
    return tgt;
}

static inline bool addConfig(Target* tgt, const char* name, bool value) {
}

static inline bool addPrebuildOp(Target* tgt, bool (*operation)(Target*)) {
}

static inline bool addPostbuildOp(Target* tgt, bool (*operation)(Target*)) {
}

static inline bool setRoot(Target* tgt, const char* path) {
    return ((tgt->root = strdup(path))) != NULL;
}

static inline bool findSystemHeader(char* dest, const char* name, size_t maxlen) {
}

static inline bool findSystemLibrary(char* dest, const char* name, size_t maxlen) {
}

static inline bool addIncludePath(Target* tgt, const char* path) {
    if (tgt->incPathCount >= tgt->incPathCap) {
        size_t amt = tgt->incPathCap == 0 ? 10 : tgt->incPathCap * 2;
        char** paths = tgt->incPathCap == 0 ? malloc(amt * sizeof(*tgt->includePaths)) : realloc(tgt->includePaths , amt * sizeof(*tgt->includePaths));
        if (!paths) { error("Allocation failure"); return false; }
        tgt->includePaths = paths;
        tgt->incPathCap = amt;
    }

    char* cpy = strdup(path);
    if (!cpy) { error("Allocation failure"); return false; }

    tgt->includePaths[tgt->incPathCount++] = cpy;
    return true;
}

static inline bool addFile(Target* tgt, const char* path) {
    if (tgt->fileCount >= tgt->fileCap) {
        size_t amt = tgt->fileCap == 0 ? 10 : tgt->fileCap * 2;
        File* files = tgt->fileCap == 0 ? malloc(amt * sizeof(*tgt->files)) : realloc(tgt->files, amt * sizeof(*tgt->files));
        if (!files) { error("Allocation failure"); return false; }
        tgt->files = files;
        tgt->fileCap = amt;
    }

    File f = {0};
    f.path = strdup(path);

    memcpy(&tgt->files[tgt->fileCount++], &f, sizeof(f));
    return true;
}

static inline bool addSourceFiles(Target* tgt, const char* dir) {
#if OS == OS_WINDOWS
    char search_path[PATH_MAX];
    snprintf(search_path, sizeof(search_path), "%s\\*.c", dir);

    WIN32_FIND_DATA ffd;
    HANDLE find_handle = FindFirstFile(search_path, &ffd);
    if (find_handle == INVALID_HANDLE_VALUE) {
        error("Failed to open directory %s", dir);
        return false;
    }

    do {
        if (!(ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            char filepath[PATH_MAX];
            snprintf(filepath, sizeof(filepath), "%s\\%s", dir, ffd.cFileName);
            if (!addFile(tgt, filepath)) {
                FindClose(find_handle);
                return false;
            }
        }
    } while (FindNextFile(find_handle, &ffd) != 0);

    FindClose(find_handle);
    return true;

#else
    DIR* d = opendir(dir);
    if (!d) {
        error("Failed to open directory %s", dir);
        return false;
    }

    struct dirent* entry;
    while ((entry = readdir(d)) != NULL) {
        if (entry->d_type == DT_REG) {
            const char* ext = strrchr(entry->d_name, '.');
            if (ext && strcmp(ext, ".c") == 0) {
                char filepath[PATH_MAX];
                snprintf(filepath, sizeof(filepath), "%s/%s", dir, entry->d_name);
                if (!addFile(tgt, filepath)) {
                    closedir(d);
                    return false;
                }
            }
        }
    }
    closedir(d);
    return true;
#endif
}

static inline bool build(Target* tgt) {
    if (!__ccompiler[0]) {
        if (!findCCompiler()) { return false; }
    }

    if (!__cppcompiler[0]) {
        if (!findCPPCompiler()) { return false; }
    }

    if (!tgt->binaryDir) {
        tgt->binaryDir = strdup("build");
    }

    // Make build dir
    // Configure header

    for(size_t i = 0; i < tgt->fileCount; i++) {
        // Build file
    }

    // Link target

    for(size_t i = 0; i < tgt->preOpCount; i++) {
        if (!tgt->prebuildOps[i](tgt)) { return false; }
    }

    for(size_t i = 0; i < tgt->postOpCount; i++) {
        if (!tgt->postbuildOps[i](tgt)) { return false; }
    }

    return true;
}

#endif //DBC_BUILD_H
