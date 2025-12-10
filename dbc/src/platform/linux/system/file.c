#include "dbc/core/core.h"
#include "dbc/core/allocator.h"
#include "dbc/core/log.h"
#include "dbc/system/file.h"
#include "dbc/system/os.h"

#include "dbc/platform/linux/system/os.h"

CPPGUARD

#define STACK_SIZE 8192
#define TO_STACKBUF(path) strbuf stackbuf = dbc_strbufStack(STACK_SIZE); dbc_strbufAppend(&stackbuf, &path);

static DBCOptNumber __dbc_fileStreamRead(DBCOptStream* stream, void* data, size_t bytes) {
    ssize_t amtRead = dbc_read(stream->data.fd, data, bytes);

    if (amtRead < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return (DBCOptNumber){ .valid = true };
        }
        else {
            return (DBCOptNumber){ .code = ERR_SYSCALL_FAIL, };
        }
    }
    else if (amtRead == 0) {
        return (DBCOptNumber){ .code = ERR_END_OF_STREAM };
    }
    else {
        return (DBCOptNumber){
            .valid = true,
            .type = DBC_NUMBER_SIZE,
            .code = ERR_SUCCESS,
            .val.size = amtRead
        };
    }
}

static DBCOptNumber __dbc_fileStreamWrite(DBCOptStream* stream, const void* data, size_t bytes) {
    ssize_t result = dbc_write(stream->data.fd, data, bytes);

    if (result == -1) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return (DBCOptNumber){ .valid = true };
        }
        else {
            return (DBCOptNumber){ .code = ERR_SYSCALL_FAIL };
        }
    }
    else if (result == 0) {
        return (DBCOptNumber){
            .valid = true,
            .code = ERR_END_OF_STREAM
        };
    }
    else {
        return (DBCOptNumber){
            .valid = true,
            .type = DBC_NUMBER_SIZE,
            .val.size = result
        };
    }
}

static void __dbc_fileStreamClose(DBCOptFile* stream) {
    dbc_close(stream->data.fd);
    stream->data.fd = -1;
}

static bool __dbc_fileStreamIsOpen(DBCOptFile* stream) {
    return stream->data.fd == -1;
}




ErrorCode dbc_specialDir(DBCSpecialDir dir, DBCSpecialDirContext* nullable ctx, strbuf* bufOut) {
    PARAM_CHECK(bufOut, return ERR_ILLEGAL_PARAMS; )
    ErrorCode code;

    dbc_strbufClear(bufOut);

    static char path[PATH_MAX];
    memset(path, 0, sizeof(path));

    switch(dir) {
        case DBC_SPECIALDIR_EXECUTABLE_DIR: {
            static const char* linkPath = "/proc/self/exe";
            if (readlink(linkPath, path, sizeof(path) - 1) < 0) {
                return ERR_SYSCALL_FAIL;
            }

            // Remove the executable name
            size_t len = dbc_strlen(path);
            for (ssize_t i = len - 1; i >= 0; i--) {
                if (path[i] == '/') {
                    path[i] = '\0';
                    break;
                }
            }

            return dbc_strbufAppend(bufOut, path);
        }
        case DBC_SPECIALDIR_CWD: {
            if (getcwd(path, sizeof(path) - 1) == NULL) {
                return ERR_SYSCALL_FAIL;
            }

            return dbc_strbufAppend(bufOut, path);
        }
        case DBC_SPECIALDIR_USER_FOLDER: {
            struct passwd* pw;
            uid_t uid = getuid();

            if ((pw = getpwuid(uid)) == NULL) {
                return ERR_SYSCALL_FAIL;
            }

            if (pw->pw_dir == NULL || pw->pw_dir[0] == '\0') {
                return ERR_BAD_ENVIRON;
            }

            return dbc_strbufAppend(bufOut, pw->pw_dir);
        }
        case DBC_SPECIALDIR_DOCUMENTS: {
            struct passwd* pw;
            uid_t uid = getuid();

            if ((pw = getpwuid(uid)) == NULL) {
                return ERR_SYSCALL_FAIL;
            }

            if (pw->pw_dir == NULL || pw->pw_dir[0] == '\0') {
                return ERR_BAD_ENVIRON;
            }

            try(dbc_strbufAppend(bufOut, pw->pw_dir)) {
                return code;
            }

            if (!dbc_strbufEndsWithChar(bufOut, '/')) {
                try(dbc_strbufAppend(bufOut, '/')) {
                    return code;
                }
            }

            try(dbc_strbufAppend(bufOut, "Documents")) {
                return code;
            }

            if (dbc_fileExists(dbc_strviewFrom(bufOut))) {
                return ERR_SUCCESS;
            }
            else {
                dbc_strbufClear(bufOut);
                return ERR_BAD_ENVIRON;
            }
        }
        case DBC_SPECIALDIR_APPDATA: {
            if (!ctx) { return ERR_CONTEXT_REQUIRED; }
            if (ctx->appName.len == 0 || !ctx->appName.data) {
                return ERR_ILLEGAL_PARAMS;
            }

            const char* base = dbc_getEnv("XDG_CONFIG_HOME");

            if (base) {
                try(dbc_strbufAppend(bufOut, base)) {
                    return code;
                }

                if (!dbc_strbufEndsWithChar(bufOut, '/')) {
                    try(dbc_strbufAppend(bufOut, '/')) {
                        return code;
                    }
                }
            }
            else {
                struct passwd* pw;
                uid_t uid = getuid();

                if ((pw = getpwuid(uid)) == NULL) {
                    return ERR_SYSCALL_FAIL;
                }

                if (pw->pw_dir == NULL || pw->pw_dir[0] == '\0') {
                    return ERR_BAD_ENVIRON;
                }

                try(dbc_strbufAppend(bufOut, pw->pw_dir)) {
                    return code;
                }

                if (!dbc_strbufEndsWithChar(bufOut, '/')) {
                    try(dbc_strbufAppend(bufOut, '/')) {
                        return code;
                    }
                }

                try(dbc_strbufAppend(bufOut, ".config/")) {
                    return code;
                }
            }

            try(dbc_strbufAppend(bufOut, ctx->appName)) {
                return code;
            }

            if (!dbc_fileExists(dbc_strviewFrom(bufOut))) {
                if (ctx->createIfNotExist) {
                    DBCMkdirContext mkdirctx = {
                        .linuxconf = {
                            .perms = ctx ? ctx->linuxconf.dirPerms : 0,
                            .recursive = true
                        }
                    };

                    try(dbc_mkdir(dbc_strviewFrom(bufOut), &mkdirctx)) {
                        return code;
                    }

                    return ERR_SUCCESS;
                }
                else {
                    dbc_strbufClear(bufOut);
                    return ERR_FILE_NOT_FOUND;
                }
            }

            return ERR_SUCCESS;
        }
        case DBC_SPECIALDIR_TEMPDIR: {
            return dbc_strbufAppend(bufOut, "/tmp");
        }
        default:
            return ERR_ILLEGAL_PARAMS;
    }

    return ERR_UNREACHABLE;
}



DBCOptFile dbc_fileOpen(strview path, const char* mode, DBCFileContext* nullable ctx) {
    if (dbc_strviewEmpty(path) || !mode || mode[0] == '\0') { return (DBCOptFile){ .code = ERR_ILLEGAL_PARAMS }; }

    int linuxFlags = 0;
    int permFlags = ctx && ctx->linuxconf.permFlags ? ctx->linuxconf.permFlags : S_IRUSR | S_IRGRP | S_IROTH | S_IWUSR | S_IWGRP;

    if (ctx && ctx->allocator) {
        DBC_ASSERT(dbc_notScratch(ctx->allocator), "It is illegal to pass the scratch allocator into functions");
    }

    bool hasRead = false;
    bool hasWrite = false;
    while(mode[0]) {
        switch(mode[0]) {
            case 'r': hasRead = true; break;
            case 'w': hasWrite = true; break;
            case 'a': linuxFlags |= O_APPEND; break;
            case 'x': linuxFlags |= O_EXCL; break;
            case 'c': linuxFlags |= O_CREAT; break;
            case 't': linuxFlags |= O_TRUNC; break;
            default:
                return (DBCOptFile){ .code = ERR_ILLEGAL_PARAMS };
        }

        mode++;
    }

    if (hasRead && hasWrite) { linuxFlags |= O_RDWR; }
    else if (hasRead) { linuxFlags |= O_RDONLY; }
    else if (hasWrite) { linuxFlags |= O_WRONLY; }

    TO_STACKBUF(path);
    int fd = open(stackbuf.data, linuxFlags, permFlags);

    if (fd == -1) {
        ErrorCode retcode = ERR_SYSCALL_FAIL;

        switch(errno) {
            case EACCES: retcode = ERR_NOT_ALLOWED; break;
            case EEXIST: retcode = ERR_FILE_EXISTS; break;
            case ENOENT: retcode = ERR_FILE_NOT_FOUND; break;
            default: break;
        }

        return (DBCOptFile){ .code = retcode};
    }

    return (DBCOptStream){
        .valid = true,
        .code = ERR_SUCCESS,
        .data.fd = fd,
        .read = __dbc_fileStreamRead,
        .write = __dbc_fileStreamWrite,
        .isOpen = __dbc_fileStreamIsOpen,
        .close = __dbc_fileStreamClose,
    };
}

void dbc_fileClose(DBCOptFile* file) {
    PARAM_CHECK(file,
        return;
    )

    if (!file->valid) { return; }

    int fd = file->data.fd;
    dbc_close(fd);

    memset(file, 0, sizeof(DBCOptFile));
    file->code = ERR_OPT_INVALID;
}

ErrorCode dbc_fileDelete(strview path) {
    PARAM_CHECK(!dbc_strviewEmpty(path), return ERR_ILLEGAL_PARAMS; )

    TO_STACKBUF(path);
    if (unlink(stackbuf.data) == -1) {
        return ERR_SYSCALL_FAIL;
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_fileTruncate(DBCOptFile* file) {
    PARAM_CHECK(file, return ERR_ILLEGAL_PARAMS; )
    if (!file->valid) { return ERR_OPT_INVALID; }

    ssize_t curpos = lseek(file->data.fd, 0, SEEK_CUR);
    if (curpos == -1) {
        return ERR_SYSCALL_FAIL;
    }

    if (ftruncate(file->data.fd, curpos) == -1) {
        return ERR_SYSCALL_FAIL;
    }

    return ERR_SUCCESS;
}

DBCOptNumber dbc_fileRead(DBCOptFile* file, void* buf, size_t maxBytes) {
    if (!file->valid) { return (DBCOptNumber){ .code = ERR_OPT_INVALID }; }

    return file->read(file, buf, maxBytes);
}

DBCOptNumber dbc_fileWrite(DBCOptFile* file, const void* buf, size_t bytes) {
    if (!file->valid) { return (DBCOptNumber){ .code = ERR_OPT_INVALID }; }

    return file->write(file, buf, bytes);
}

DBCOptNumber dbc_fileSeek(DBCOptFile* file, ssize_t offset, int whence) {
    PARAM_CHECK(file && (whence == DBC_SEEK_CUR || whence == DBC_SEEK_END || whence == DBC_SEEK_SET), 
        return (DBCOptNumber){ .code = ERR_ILLEGAL_PARAMS };
    )

    if (!file->valid) {
        return (DBCOptNumber){ .code = ERR_OPT_INVALID };
    }

    int fd = file->data.fd;
    int linuxWhence;

    switch (whence) {
        case DBC_SEEK_CUR: linuxWhence = SEEK_CUR; break;
        case DBC_SEEK_END: linuxWhence = SEEK_END; break;
        case DBC_SEEK_SET: linuxWhence = SEEK_SET; break;
        default: return (DBCOptNumber){ .code = ERR_ILLEGAL_PARAMS };
    }

    ssize_t res = lseek(fd, offset, linuxWhence);

    if (res >= 0) {
        return (DBCOptNumber){
            .valid = true,
            .type = DBC_NUMBER_SIZE,
            .val.size = res
        };
    }
    else {
        return (DBCOptNumber){ .code = ERR_SYSCALL_FAIL };
    }
}

DBCOptNumber dbc_fileTell(DBCOptFile* file) {
    PARAM_CHECK(file,
        return (DBCOptNumber){ .code = ERR_ILLEGAL_PARAMS };
    )

    if (!file->valid) {
        return (DBCOptNumber){ .code = ERR_OPT_INVALID };
    }

    int fd = file->data.fd;
    ssize_t res = lseek(fd, 0, SEEK_CUR);

    if (res >= 0) {
        return (DBCOptNumber){
            .valid = true,
            .type = DBC_NUMBER_SIZE,
            .val.size = res
        };
    }
    else {
        return (DBCOptNumber){ .code = ERR_SYSCALL_FAIL };
    }
}

size_t dbc_fileSize(strview path) {
    if (dbc_strviewEmpty(path)) { return false; }

    TO_STACKBUF(path);
    struct stat s;
    if (stat(stackbuf.data, &s) == 0) {
        return s.st_size;
    }

    return 0;
}

bool dbc_fileExists(strview path) {
    if (dbc_strviewEmpty(path)) { return false; }

    TO_STACKBUF(path);
    struct stat s;
    if (stat(stackbuf.data, &s) == 0) {
        return S_ISREG(s.st_mode) || S_ISDIR(s.st_mode);
    }

    return false;
}


ErrorCode dbc_fileInfo(strview path, DBCFileInfo* finfo) {
    if (dbc_strviewEmpty(path)) { return ERR_ILLEGAL_PARAMS; }
    if (!finfo) { return ERR_ILLEGAL_PARAMS; }

    TO_STACKBUF(path);
    struct stat s;
    if (stat(stackbuf.data, &s) != 0) {
        return ERR_FILE_NOT_FOUND;
    }

    finfo->size = s.st_size;
    finfo->creationTime = s.st_ctime;
    finfo->lastModified = s.st_mtime;
    finfo->isDir = S_ISDIR(s.st_mode);
    return ERR_SUCCESS;
}

typedef struct DBCLinuxDirIter {
    DBCAllocator* allocator;
    DIR* dirent;

    str* path;
    bool details;
} DBCLinuxDirIter;


ErrorCode dbc_dirIter(strview path, DBCDirIter** dirOut, DBCDirIterContext* nullable ctx) {
    DBCAllocator* a = ctx && ctx->allocator ? ctx->allocator : dbc_scratchAllocator();
    bool details = ctx && ctx->skipDetails ? false : true;

    DBCLinuxDirIter* dir = dbc_alloc(a, sizeof(DBCLinuxDirIter));
    if (!dir) {
        return ERR_ALLOC_FAIL;
    }

    memset(dir, 0, sizeof(DBCLinuxDirIter));
    dir->allocator = a;
    dir->details = details;
    dir->path = dbc_strdup(a, path);

    if (!dir->path) {
        dbc_free(a, dir);
        return ERR_ALLOC_FAIL;
    }

    dir->dirent = opendir(dir->path->data);
    if (!dir->dirent) {
        dbc_free(a, dir);
        return ERR_SYSCALL_FAIL;
    }

    *dirOut = (DBCDirIter*)dir;
    return ERR_SUCCESS;
}

void dbc_dirClose(DBCDirIter* dir) {
    if (!dir) { return; }

    DBCLinuxDirIter* iter = (DBCLinuxDirIter*)dir;
    closedir(iter->dirent);
    dbc_free(iter->allocator, iter->path);
    dbc_free(iter->allocator, iter);
}

ErrorCode dbc_dirNext(DBCDirIter* dir, DBCDirEntry* entryOut) {
    PARAM_CHECK(dir && entryOut, return ERR_ILLEGAL_PARAMS; )
    DBCLinuxDirIter* iter = (DBCLinuxDirIter*)dir;

    struct dirent* ent = readdir(iter->dirent);
    if (!ent) {
        *entryOut = (DBCDirEntry){
            .type = DBC_DIRENT_END
        };

        return ERR_SUCCESS;
    }

    if (dbc_strequal(ent->d_name, ".") || dbc_strequal(ent->d_name, "..")) {
        return dbc_dirNext(dir, entryOut);
    }

    switch (ent->d_type) {
        case DT_REG:
            entryOut->type = DBC_DIRENT_FILE;
            break;
        case DT_DIR:
            entryOut->type = DBC_DIRENT_DIR;
            break;
        case DT_LNK:
            entryOut->type = DBC_DIRENT_SYMLINK;
            break;
        default:
            entryOut->type = DBC_DIRENT_OTHER;
            break;
    }

    dbc_strncpy(entryOut->name, ent->d_name, sizeof(entryOut->name));

    if (iter->details) {
        ErrorCode code;

        DBC_SCRATCH_PUSH();
        strbuf buf = dbc_strbufInit(dbc_scratchAllocator());

        try(dbc_strbufAppend(&buf, iter->path)) {
            goto faildetail;
        }

        if (!dbc_strbufEndsWithChar(&buf, '/')) {
            try(dbc_strbufAppendChar(&buf, '/')) {
                goto faildetail;
            }
        }

        struct stat s = {0};
        if (stat(buf.data, &s) != 0) {
            goto faildetail;
        }

        entryOut->fileSize = s.st_size;
        entryOut->created = s.st_ctime;
        entryOut->lastModified = s.st_mtime;
faildetail:
        DBC_SCRATCH_POP();
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_mkdir(strview path, DBCMkdirContext* nullable ctx) {
    ErrorCode code = ERR_SUCCESS;
    bool recursive = ctx ? ctx->linuxconf.recursive : false;
    int perms = ctx && ctx->linuxconf.perms != 0 ? ctx->linuxconf.perms : 0755;

    DBC_SCRATCH_PUSH();

    if (!recursive) {
        char* buf = dbc_alloc(dbc_scratchAllocator(), path.len + 1);
        memcpy(buf, path.data, path.len);
        buf[path.len] = '\0';

        if (mkdir(buf, perms) != 0) {
            code = ERR_SYSCALL_FAIL;
            goto fail;
        }
    }
    else {
        strbuf buf = dbc_strbufInit(dbc_scratchAllocator());

        for (size_t i = 0; i < path.len; i++) {
            if (path.data[i] == '/' && i > 0 && i < path.len - 1) {
                bool exists = false;
                struct stat s;
                if (stat(buf.data, &s) == 0) {
                    exists = true;
                }

                if (exists && !S_ISDIR(s.st_mode)) {
                    code = ERR_FILE_EXISTS;
                    goto fail;
                }
                else if (!exists) {
                    if (mkdir(buf.data, perms) != 0) {
                        code = ERR_SYSCALL_FAIL;
                        goto fail;
                    }
                }

                try(dbc_strbufAppend(&buf, path.data[i])) {
                    goto fail;
                }
            }
            else {
                try(dbc_strbufAppend(&buf, path.data[i])) {
                    goto fail;
                }
            }
        }

        bool exists = false;
        struct stat s;
        if (stat(buf.data, &s) == 0) {
            exists = true;
        }

        if (exists && !S_ISDIR(s.st_mode)) {
            code = ERR_FILE_EXISTS;
            goto fail;
        }
        else if (!exists) {
            if (mkdir(buf.data, perms) != 0) {
                code = ERR_SYSCALL_FAIL;
                goto fail;
            }
        }
    }

fail:
    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_specialfileTempFile(strbuf* pathOut) {
    ErrorCode code;

    char id[7];
    id[sizeof(id) - 1] = '\0';

    DBCOptFile f = dbc_fileOpen(dbc_sv("/dev/random"), "r", NULL);
    if (!f.valid) { return f.code; }
    dbc_fileRead(&f, id, sizeof(id) - 1);
    dbc_fileClose(&f);

    static const char alphanumeric[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

    for(size_t i = 0; i < sizeof(id) - 1; i++) {
        id[i] = alphanumeric[id[i] % sizeof(alphanumeric)];
    }

    if ((code = dbc_strbufAppendCstr(pathOut, "/tmp/dbcfile"))) { return code; }
    if ((code = dbc_strbufAppendCstr(pathOut, id))) { return code; }
    return ERR_SUCCESS;
}


ErrorCode dbc_libraryOpen(strview path, DBCLibContext* nullable ctx, DBCLibrary* libOut) {
    PARAM_CHECK(!dbc_strviewEmpty(path) && libOut, return ERR_ILLEGAL_PARAMS; );

    int flags = ctx && ctx->linuxconf.libFlags != 0 ? ctx->linuxconf.libFlags : RTLD_LAZY;


    TO_STACKBUF(path);
    void* l = dlopen(stackbuf.data, flags);
    if (!l) {
        libOut = NULL;
        return ERR_SYSCALL_FAIL;
    }

    DBC_VERBOSE("Lib loaded: {strview}", path);

    *libOut = l;
    return ERR_SUCCESS;
}

void dbc_libraryClose(DBCLibrary library) {
    if (!library) { return; }
    dlclose(library);
}

ErrorCode dbc_librarySymbol(DBCLibrary library, const char* name, void** symbolOut) {
    if (!library || !name || !symbolOut) { return ERR_ILLEGAL_PARAMS; }

    void* sym = dlsym(library, name);
    *symbolOut = sym;
    return sym ? ERR_SUCCESS : ERR_NO_SUCH_SYMBOL;
}

ErrorCode dbc_executableLocate(const char* name, strbuf* bufOut) {
    if (!bufOut || !name || name[0] == '\0') { return ERR_ILLEGAL_PARAMS; }

    if (dbc_fileExists(dbc_strviewFrom(name))) {
        return dbc_strbufAppendCstr(bufOut, name);
    }

    strview path = dbc_strviewFromC(dbc_getEnv("PATH"));
    if (path.len == 0) { return ERR_BAD_ENVIRON; }

    while(path.len > 0) {
        dbc_strbufClear(bufOut);

        strview component = dbc_strviewPopUntilChar(&path, ':');
        dbc_strviewPopChar(&path);

        if (dbc_strbufAppendStrview(bufOut, component) != ERR_SUCCESS) {
            return ERR_INSUFFICIENT_SPACE;
        }

        if (!dbc_strbufEndsWithChar(bufOut, '/')) {
            dbc_strbufAppendChar(bufOut, '/');
        }

        if (dbc_strbufAppendCstr(bufOut, name) != ERR_SUCCESS) {
            return ERR_INSUFFICIENT_SPACE;
        }

        if (dbc_fileExists(dbc_strviewFrom(bufOut))) {
            return ERR_SUCCESS;
        }
    }

    dbc_strbufClear(bufOut);
    return ERR_FILE_NOT_FOUND;
}


ErrorCode dbc_libraryLocate(const char* name, strbuf* bufOut) {
    if (!name || !bufOut) { return ERR_ILLEGAL_PARAMS; }


    ErrorCode code;
    dbc_strbufClear(bufOut);

    // Method 1: Check local dir
    if ((code = dbc_specialDir(DBC_SPECIALDIR_EXECUTABLE_DIR, NULL, bufOut)) != ERR_SUCCESS) {
        DBC_VERBOSE("dbc_libraryLocate: Failed to get executable dir. Trying method 2.");
        goto method2;
    }

    if (!dbc_strbufEndsWithChar(bufOut, '/') && (code = dbc_strbufAppendChar(bufOut, '/')) != ERR_SUCCESS) {
        DBC_VERBOSE("dbc_libraryLocate: Failed to append / to buffer. Trying method 2.");
        goto method2;
    }

    if ((code = dbc_strbufAppendCstr(bufOut, name)) != ERR_SUCCESS) {
        DBC_VERBOSE("dbc_libraryLocate: Failed to append libname to buffer. Trying method 2.");
        goto method2;
    }

    if (dbc_fileExists(dbc_strviewFrom(bufOut))) {
        DBC_VERBOSE("Located {char*} -> {strbuf*}", name, bufOut);
        return ERR_SUCCESS;
    }


    // Method 2: Get the path from ldconfig
    method2:
    dbc_strbufClear(bufOut);

    DBCProcessCTX ctx = {
        .isReadable = true,
        .waitForExit = false,
        .isBlocking = false
    };

    const char* ldconfigArgs[] = { "-p", NULL };
    DBCOptProc proc = dbc_processSpawn("ldconfig", ldconfigArgs, &ctx);

    if (!proc.valid) {
        DBC_VERBOSE("dbc_libraryLocate: Failed to execute ldconfig ({code}). Trying method 3.", proc.code);
        goto method3;
    }

    #define PROC_CHUNK_SIZE 4096
    char buffer[PROC_CHUNK_SIZE + 1] = {0};
    size_t amtRead = 0;
    int writeStage = 0;
    size_t nameLen = dbc_strlenC(name);
    size_t nameIndex = 0;
    bool found = false;

    DBCOptNumber res;

    while((res = dbc_streamRead(&proc, buffer, PROC_CHUNK_SIZE)).valid) {
        amtRead = res.val.size;

        for(size_t i = 0; i < amtRead; i++) {
            if (writeStage == 0) {
                if (name[nameIndex] == '\0') {
                    if (buffer[i] == ' ') { // Found exact match
                        writeStage = 1;
                    }
                    else {  // Was a partial match, keep going
                        nameIndex = 0;
                    }
                }
                else if (buffer[i] == name[nameIndex]) {
                    nameIndex++;
                }
                else {
                    nameIndex = 0;
                }
            }
            else if (writeStage == 1) {
                if (buffer[i] == '/') {
                    if ((code = dbc_strbufAppendChar(bufOut, buffer[i])) != ERR_SUCCESS) {
                        return code;
                    }

                    writeStage = 2;
                }
            }
            else if (writeStage == 2) {
                if (buffer[i] == '\n') {
                    found = true;
                    writeStage = 3;
                    break;
                }

                if ((code = dbc_strbufAppendChar(bufOut, buffer[i])) != ERR_SUCCESS) {
                    return code;
                }
            }
            else if (writeStage == 3) {
                break;
            }
       }
    }

    if (!dbc_streamValidClose(res)) {
        DBC_VERBOSE("dbc_libraryLocate: Failed to read child process ({code}). Trying method 3.", res.code);
    }

    dbc_processClose(&proc);

    if (found) {
        DBC_VERBOSE("Located {char*} -> {strbuf*}", name, bufOut);
        return ERR_SUCCESS;
    }


    // Method 3: brute force
    method3:
    dbc_strbufClear(bufOut);

    static const char* const libPaths[] = {
        "/lib/",
        "/usr/lib/",
        "/usr/local/lib/",
        "/usr/lib64/",
        "/usr/lib/x86_64-linux-gnu/"
    };

    for(size_t i = 0; i < sizeof(libPaths) / sizeof(libPaths[0]); i++) {
        dbc_strbufClear(bufOut);

        if ((code = dbc_strbufAppendCstr(bufOut, libPaths[i])) != ERR_SUCCESS) {
            DBC_VERBOSE("dbc_libraryLocate: Failed to append base path. Failed.");
            return code;
        }

        if ((code = dbc_strbufAppendCstr(bufOut, name)) != ERR_SUCCESS) {
            DBC_VERBOSE("dbc_libraryLocate: Failed to append lib name. Failed.");
            return code;
        }

        if (dbc_fileExists(dbc_strviewFrom(bufOut))) {
            DBC_VERBOSE("Located {char*} -> {strbuf*}", name, bufOut);
            return ERR_SUCCESS;
        }
    }

    dbc_strbufClear(bufOut);
    DBC_VERBOSE("Failed to locate {char*}", name);
    return ERR_LIBRARY_NOT_FOUND;
}

CPPEND