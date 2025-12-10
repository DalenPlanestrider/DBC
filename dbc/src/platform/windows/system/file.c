#include "dbc/system/file.h"
#include "dbc/platform/windows/system/os.h"
#include "dbc/core/log.h"
/*

static bool dbc_wcharIsAlpha(wchar_t chara) {
    return (chara >= 'A' && chara <= 'Z') || (chara >= 'a' && chara <= 'z');
}

static wchar_t dbc_wcharToLower(wchar_t chara) {
    if (chara >= 'A' && chara <= 'Z') {
        return chara - 'A' + 'a';
    }
    else {
        return chara;
    }
}

static ErrorCode dbc_winWorkDirRaw(strbuf* bufOut) {
    ErrorCode code = ERR_SUCCESS;
    DBC_SCRATCH_PUSH();

    DWORD size = GetCurrentDirectoryW(0, NULL);
    if (size == 0) {
        code = ERR_SYSCALL_FAIL;
        goto fail;
    }

    wchar_t* rawPath = (wchar_t*) dbc_alloc(dbc_scratchAllocator(), (size + 1) * sizeof(wchar_t));
    if (rawPath == NULL) {
        code = ERR_ALLOC_FAIL;
        goto fail;
    }

    if (GetCurrentDirectoryW(size, rawPath) == 0) {
        code = ERR_SYSCALL_FAIL;
        goto fail;
    }

    try(dbc_strbufAppendWCstr(bufOut, rawPath)) {
        goto fail;
    }

fail:
    DBC_SCRATCH_POP();
    return code;
}

static ErrorCode dbc_winPathToDBCPath(wchar_t* path, size_t pathLen, strbuf* bufOut) {
    ErrorCode code = ERR_SUCCESS;
    DBC_SCRATCH_PUSH();

    if (pathLen >= 2) {
        if (dbc_wcharIsAlpha(path[0]) && path[1] == L':') { // Is drive path
            if (pathLen < 3 || path[2] != L'\\') {
                code = ERR_PARSE_FAIL;
                goto end;
            }

            try(dbc_strbufAppend(bufOut, '/')) { goto end; }

            wchar_t lower = dbc_wcharToLower(path[0]);
            DBC_ASSERT(lower >= 'a' && lower <= 'z', "Not safe to convert to regular char");

            try(dbc_strbufAppendChar(bufOut, (char)lower)) { goto end; }

            DWORD size = WideCharToMultiByte(CP_UTF8, 0, path, pathLen, NULL, 0, NULL, NULL);
            char* chars = dbc_alloc(dbc_scratchAllocator(), (size + 1) * sizeof(char));
            if (!chars) {
                code = ERR_ALLOC_FAIL;
                goto end;
            }

            if (WideCharToMultiByte(CP_UTF8, 0, path, pathLen, chars, size, NULL, NULL) == 0) {
                code = ERR_WIN_ENCODING;
                goto end;
            }

            chars[size] = '\0';

            for (size_t i = 2; i < size; i++) {
                if (chars[i] == '\\') {
                    try(dbc_strbufAppend(bufOut, '/')) { goto end; }
                }
                else {
                    try(dbc_strbufAppend(bufOut, chars[i])) { goto end; }
                }
            }
        }
        else if (path[0] == L'\\' && path[1] == L'\\') {
            if (pathLen >= 4 && path[2] == L'?' && path[3] == L'\\') { // Is prefixed path
                code = dbc_winPathToDBCPath(path + 4, pathLen - 4, bufOut); // just strip out the prefix
            }
            else { // Is UNC path
                // TODO: figure out what to do with this
                DBC_WARN("Unable to convert UNC path");
            }
        }
        else { // Is relative path
            DWORD size = WideCharToMultiByte(CP_UTF8, 0, path, pathLen, NULL, 0, NULL, NULL);
            char* chars = dbc_alloc(dbc_scratchAllocator(), (size + 1) * sizeof(char));
            if (!chars) {
                code = ERR_ALLOC_FAIL;
                goto end;
            }

            if (WideCharToMultiByte(CP_UTF8, 0, path, pathLen, chars, size, NULL, NULL) == 0) {
                code = ERR_WIN_ENCODING;
                goto end;
            }

            chars[size] = '\0';

            for (size_t i = 0; i < size; i++) {
                if (chars[i] == '\\') {
                    try(dbc_strbufAppend(bufOut, '/')) { goto end; }
                }
                else {
                    try(dbc_strbufAppend(bufOut, chars[i])) { goto end; }
                }
            }
        }
    }
    else {
        code = ERR_PARSE_FAIL;
    }


end:
    DBC_SCRATCH_POP();
    return code;
}


static ErrorCode dbc_dbcPathToWinPath(const char* data, size_t pathLen, DBCAllocator* alloc, wchar_t** strOut, size_t* lenOut) {
    ErrorCode code = ERR_SUCCESS;
    bool isAbsolute = data[0] == '/';

    DBC_SCRATCH_PUSH();
    strbuf buf = dbc_strbufInit(dbc_scratchAllocator());

    if (!isAbsolute) {
        try(dbc_strbufAppendWCstr(&buf, L"\\\\?\\")) { goto fail; }
        try(dbc_winWorkDirRaw(&buf)) { goto fail;}

        wchar_t lastChar;
        memcpy(&lastChar, buf.data + buf.buflen - sizeof(lastChar), sizeof(lastChar));

        if (lastChar != L'\\') {
            dbc_strbufAppendWChar(&buf, L'\\');
        }

        DWORD wchars = MultiByteToWideChar(CP_UTF8, 0, data, pathLen, NULL, 0);
        if (wchars <= 0) { code = ERR_WIN_ENCODING; goto fail; }

        wchar_t* wideChars = dbc_alloc(dbc_scratchAllocator(), (wchars + 1) * sizeof(wchar_t));
        if (!wideChars) { code = ERR_ALLOC_FAIL; goto fail; }

        if (MultiByteToWideChar(CP_UTF8, 0, data, pathLen, wideChars, wchars) <= 0) {
            code = ERR_WIN_ENCODING;
            goto fail;
        }

        wideChars[wchars] = L'\0';

        for (size_t i = 0; i < wchars; i++) {
            wchar_t chara = wideChars[i];

            if (chara == L'\\') {
                try(dbc_strbufAppendWChar(&buf, L'\\')) { goto fail; }
            }
            else {
                try(dbc_strbufAppendWChar(&buf, chara)) { goto fail; }
            }
        }
    }
    else {
        // handle drive mapping and stuff
    }

    // Do UTF8-16 conversion, append input path
    // allocate and write out wide string.

fail:
    DBC_SCRATCH_POP();
    return code;
}
*/


ErrorCode dbc_specialdirExecutableDir(strbuf* bufOut) {
    ErrorCode code = ERR_SUCCESS;
    DBC_SCRATCH_PUSH();

    size_t len = 0;
    wchar_t pathBuf[4096] = {0};
    static const size_t pathBufSize = sizeof(pathBuf) / sizeof(pathBuf[0]) - 1;

    HMODULE hModule = GetModuleHandleW(NULL);
    if (hModule == NULL) {
        DBC_VERBOSE("GetModuleHandleW failed");
        goto fail;
    }

    if ((len = GetModuleFileNameW(hModule, pathBuf, (sizeof(pathBuf) / sizeof(pathBuf[0])) - 1)) == 0) {
        DBC_VERBOSE("GetModuleFileNameW failed");
        goto fail;
    }

    char* string;
    try(dbc_utf16To8(dbc_scratchAllocator(), pathBuf, len, &string, NULL)) {
        goto fail;
    }

    try(dbc_strbufAppend(bufOut, string)) { goto fail; }

fail:
    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_specialdirCWD(strbuf* bufOut) {
    ErrorCode code = ERR_SUCCESS;

    DBC_SCRATCH_PUSH();
    DWORD size = GetCurrentDirectoryW(0, NULL);
    if (size == 0) {
        code = ERR_SYSCALL_FAIL;
        goto fail;
    }

    wchar_t* wide = dbc_alloc(dbc_scratchAllocator(), (size + 1) * sizeof(wchar_t));
    if (!wide) {
        code = ERR_ALLOC_FAIL;
        goto fail;
    }

    if (GetCurrentDirectoryW(size, wide) == 0) {
        code = ERR_SYSCALL_FAIL;
        goto fail;
    }

    wide[size] = L'\0';

    char* string;
    try(dbc_utf16To8(dbc_scratchAllocator(), wide, -1, &string, NULL)) {
        goto fail;
    }

    code = dbc_strbufAppend(bufOut, string);
fail:
    DBC_SCRATCH_POP();
    return code;
}


ErrorCode dbc_specialdirUserFolder(strbuf* bufOut) {
    ErrorCode code = ERR_SUCCESS;
    PWSTR wide = NULL;
    HRESULT res = SHGetKnownFolderPath(&FOLDERID_Profile, 0, NULL, &wide);

    if (res != S_OK) {
        return ERR_SYSCALL_FAIL;
    }

    DBC_SCRATCH_PUSH();

    char* string;
    try(dbc_utf16To8(dbc_scratchAllocator(), wide, -1, &string, NULL)) {
        goto fail;
    }

    try(dbc_strbufAppend(bufOut, string)) { goto fail; }
fail:
    CoTaskMemFree(wide);
    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_specialdirDocuments(strbuf* bufOut) {
    ErrorCode code = ERR_SUCCESS;
    PWSTR wide = NULL;
    HRESULT res = SHGetKnownFolderPath(&FOLDERID_Profile, 0, NULL, &wide);

    if (res != S_OK) {
        return ERR_SYSCALL_FAIL;
    }

    DBC_SCRATCH_PUSH();

    char* string;
    try(dbc_utf16To8(dbc_scratchAllocator(), wide, -1, &string, NULL)) {
        goto fail;
    }

    try(dbc_strbufAppend(bufOut, string)) { goto fail; }
fail:
    CoTaskMemFree(wide);
    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_specialdirAppData(strview appName, bool createIfNotExist, strbuf* bufOut) {
    ErrorCode code = ERR_SUCCESS;
    PWSTR wide = NULL;
    HRESULT res = SHGetKnownFolderPath(&FOLDERID_LocalAppData, 0, NULL, &wide);

    if (res != S_OK) {
        return ERR_SYSCALL_FAIL;
    }

    DBC_SCRATCH_PUSH();

    char* string;
    try(dbc_utf16To8(dbc_scratchAllocator(), wide, -1, &string, NULL)) {
        goto fail;
    }

    strbuf compositePath = dbc_strbufInit(dbc_scratchAllocator());

    try(dbc_strbufAppend(&compositePath, string)) { goto fail; }
    if (!dbc_strbufEndsWithChar(&compositePath, '\\')) {
        try(dbc_strbufAppend(&compositePath, '/')) { goto fail; }
    }

    try(dbc_strbufAppend(&compositePath, appName)) { goto fail; }

    wchar_t* widePath;
    try(dbc_utf8To16(dbc_scratchAllocator(), compositePath.data, -1, &widePath, NULL)) {
        goto fail;
    }

    DWORD attributes = GetFileAttributesW(widePath);

    if (attributes == INVALID_FILE_ATTRIBUTES) {
        if (createIfNotExist) {
            if (!CreateDirectoryW(widePath, NULL)) {
                code = ERR_SYSCALL_FAIL;
                goto fail;
            }
        }
        else {
            code = ERR_FILE_NOT_FOUND;
            goto fail;
        }
    }

    try(dbc_strbufAppend(bufOut, compositePath.data)) { goto fail; }

fail:
    CoTaskMemFree(wide);
    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_specialdirTempDir(strbuf* bufOut) {
    ErrorCode code = ERR_SUCCESS;

    DBC_SCRATCH_PUSH();
    DWORD len = GetTempPath2W(0, NULL);
    if (len <= 0) {
        code = ERR_SYSCALL_FAIL;
        goto fail;
    }

    wchar_t* path = dbc_alloc(dbc_scratchAllocator(), (len + 1) * sizeof(wchar_t));
    if (!path) {
        code = ERR_ALLOC_FAIL;
        goto fail;
    }

    if (GetTempPath2W(len, path) <= 0) {
        code = ERR_SYSCALL_FAIL;
        goto fail;
    }

    path[len] = L'\0';

    char* string;
    try(dbc_utf16To8(dbc_scratchAllocator(), path, -1, &string, NULL)) {
        goto fail;
    }

    try(dbc_strbufAppend(bufOut, string)) {
        goto fail;
    }

fail:
    DBC_SCRATCH_POP();
    return code;
}


ErrorCode dbc_specialDir(DBCSpecialDir dir, DBCSpecialDirContext* nullable ctx, strbuf* bufOut) {
    PARAM_CHECK(bufOut, return ERR_ILLEGAL_PARAMS; );

    switch (dir) {
        case DBC_SPECIALDIR_USER_FOLDER:
            return dbc_specialdirUserFolder(bufOut);
        case DBC_SPECIALDIR_DOCUMENTS:
            return dbc_specialdirDocuments(bufOut);
        case DBC_SPECIALDIR_APPDATA:
            if (!ctx) { return ERR_CONTEXT_REQUIRED; }
            return dbc_specialdirAppData(ctx->appName, ctx->createIfNotExist, bufOut);
        case DBC_SPECIALDIR_TEMPDIR:
            return dbc_specialdirTempDir(bufOut);
        default:
            return ERR_ILLEGAL_PARAMS;
    }
}

ErrorCode dbc_specialfileTempFile(strbuf* pathOut) {
    ErrorCode code = ERR_SUCCESS;
    DBC_SCRATCH_PUSH();

    strbuf tempDir = dbc_strbufInit(dbc_scratchAllocator());
    try(dbc_specialdirTempDir(&tempDir)) { goto fail; }

    wchar_t* widePath;
    try(dbc_utf8To16(dbc_scratchAllocator(), tempDir.data, -1, &widePath, NULL)) {
        goto fail;
    }

    wchar_t wideFileName[MAX_PATH] = {0};

    GetTempFileNameW(widePath, L"dbc", 0, wideFileName);

    char* fileName;
    try(dbc_utf16To8(dbc_scratchAllocator(), wideFileName, -1, &fileName, NULL)) {
        goto fail;
    }

    try(dbc_strbufAppend(pathOut, tempDir.data)) { goto fail; }

    if (!dbc_strbufEndsWithChar(pathOut, '\\')) {
        try(dbc_strbufAppend(pathOut, '/')) { goto fail; }
    }

    try(dbc_strbufAppend(pathOut, fileName)) { goto fail; }

fail:
    DBC_SCRATCH_POP();
    return code;
}


static DBCOptNumber __dbc_fileRead(DBCOptStream* self, void* buffer, size_t bytes) {
    HANDLE handle = self->data.pointer;

    DWORD bytesRead = 0;

    if (!ReadFile(handle, buffer, (DWORD)bytes, &bytesRead, NULL)) {
        DWORD error = GetLastError();
        return (DBCOptNumber){ .code = ERR_SYSCALL_FAIL };
    }

    return (DBCOptNumber){
        .valid = true,
        .type = DBC_NUMBER_SIZE,
        .val.size = bytesRead
    };
}

static DBCOptNumber __dbc_fileWrite(DBCOptStream* self, const void* buffer, size_t bytes) {
    HANDLE handle = self->data.pointer;

    DWORD bytesWritten = 0;

    if (!WriteFile(handle, buffer, (DWORD)bytes, &bytesWritten, NULL)) {
        DWORD error = GetLastError();
        return (DBCOptNumber){ .code = ERR_SYSCALL_FAIL };
    }

    return (DBCOptNumber){
        .valid = true,
        .type = DBC_NUMBER_SIZE,
        .val.size = bytesWritten
    };
}

static bool __dbc_fileIsOpen(DBCOptStream* self) {
    return self->valid && self->data.pointer != NULL;
}

static DBCOptNumber __dbc_fileSeek(DBCOptStream* self, ssize_t offset, int whence) {
    HANDLE handle = self->data.pointer;
    DWORD moveMethod;

    switch (whence) {
    case DBC_SEEK_CUR:
        moveMethod = FILE_CURRENT;
        break;
    case DBC_SEEK_END:
        moveMethod = FILE_END;
        break;
    case DBC_SEEK_SET:
        moveMethod = FILE_BEGIN;
        break;
    default:
        return (DBCOptNumber){ .code = ERR_ILLEGAL_PARAMS };
    }

    LARGE_INTEGER liOffset, liNewPosition;
    liOffset.QuadPart = offset;

    if (!SetFilePointerEx(handle, liOffset, &liNewPosition, moveMethod)) {
        DWORD error = GetLastError();
        return (DBCOptNumber){ .code = ERR_SYSCALL_FAIL };
    }

    return (DBCOptNumber){
        .valid = true,
        .type = DBC_NUMBER_SIZE,
        .val.size = liNewPosition.QuadPart
    };
}

static void __dbc_fileClose(DBCOptStream* self) {
    if (self->valid) {
        CloseHandle(self->data.pointer);
        memset(self, 0, sizeof(*self));
        self->code = ERR_OPT_INVALID;
    }
}

DBCOptFile dbc_fileOpen(strview path, const char* mode, DBCFileContext* nullable ctx) {
    ErrorCode code = ERR_SUCCESS;
    DBC_SCRATCH_PUSH();

    wchar_t* winPath = NULL;

    try(dbc_utf8To16(dbc_scratchAllocator(), path.data, path.len, &winPath, NULL)) {
        goto fail;
    }


    DWORD access = 0;
    DWORD creation = 0;

    bool hadAppend = false;

    while (*mode) {
        switch (*mode) {
            case 'r':
                access |= GENERIC_READ;
                break;
            case 'w':
                access |= GENERIC_WRITE;
                break;
            case 'a':
                access = GENERIC_READ | GENERIC_WRITE;
                hadAppend = true;
                break;
            case 'x':
                if (creation != 0) { code = ERR_ILLEGAL_PARAMS; goto fail; }
                creation = CREATE_NEW;
                break;
            case 'c':
                if (creation != 0) { code = ERR_ILLEGAL_PARAMS; goto fail; }
                creation = OPEN_ALWAYS;
                break;
            case 't':
                if (creation != 0) { code = ERR_ILLEGAL_PARAMS; goto fail; }
                creation = TRUNCATE_EXISTING;
                break;
        }

        mode++;
    }

    if (creation == 0) {
        creation = OPEN_EXISTING;
    }

    // TRUNCATE_EXISTING requires GENERIC_WRITE
    if (creation == TRUNCATE_EXISTING && !(access & GENERIC_WRITE)) {
        access |= GENERIC_WRITE;
    }

    DWORD shareMode = ctx && ctx->windows.shareMode ? ctx->windows.shareMode : FILE_SHARE_READ;
    LPSECURITY_ATTRIBUTES secAttribs = ctx && ctx->windows.securityAttribs ? ctx->windows.securityAttribs : NULL;
    DWORD fileAttribs = ctx && ctx->windows.fileAttribs ? ctx->windows.fileAttribs : FILE_ATTRIBUTE_NORMAL;

    HANDLE fileHandle = CreateFileW(
        winPath,
        access,
        shareMode,
        secAttribs,
        creation,
        fileAttribs,
        NULL
    );

    DBC_SCRATCH_POP();

    if (fileHandle == INVALID_HANDLE_VALUE) {
        code = ERR_SYSCALL_FAIL;
        goto fail;
    }

    if (hadAppend) {
        SetFilePointer(fileHandle, 0, NULL, FILE_END);
    }

    DBCOptFile f = {
        .valid = true,
        .close = __dbc_fileClose,
        .read = __dbc_fileRead,
        .write = __dbc_fileWrite,
        .isOpen = __dbc_fileIsOpen,
        .seek = __dbc_fileSeek,
        .data.pointer = fileHandle,
    };

    return f;
fail:
    DBC_SCRATCH_POP();
    return (DBCOptFile){
        .code = code,
    };
}

void dbc_fileClose(DBCOptFile* file) {
    if (!file || !file->valid) { return; }
    dbc_streamClose(file);
}

DBCOptNumber dbc_fileRead(DBCOptFile* file, void* buf, size_t maxBytes) {
    PARAM_CHECK(file && buf && maxBytes > 0, return (DBCOptNumber){ .code = ERR_ILLEGAL_PARAMS }; );
    if (!file->valid) { return (DBCOptNumber){ .code = ERR_OPT_INVALID }; }

    return dbc_streamRead(file, buf, maxBytes);
}

DBCOptNumber dbc_fileWrite(DBCOptFile* file, const void* buf, size_t bytes) {
    PARAM_CHECK(file && buf && bytes > 0, return (DBCOptNumber){ .code = ERR_ILLEGAL_PARAMS }; );
    if (!file->valid) { return (DBCOptNumber){ .code = ERR_OPT_INVALID }; }

    return dbc_streamWrite(file, buf, bytes);
}

DBCOptNumber dbc_fileSeek(DBCOptFile* file, ssize_t offset, int whence) {
    PARAM_CHECK(file, return (DBCOptNumber){ .code = ERR_ILLEGAL_PARAMS }; );
    if (!file->valid) { return (DBCOptNumber){ .code = ERR_OPT_INVALID }; }

    return dbc_streamSeek(file, offset, whence);
}

DBCOptNumber dbc_fileTell(DBCOptFile* file) {
    PARAM_CHECK(file, return (DBCOptNumber){ .code = ERR_ILLEGAL_PARAMS }; );
    if (!file->valid) { return (DBCOptNumber){ .code = ERR_OPT_INVALID }; }

    HANDLE handle = file->data.pointer;
    LARGE_INTEGER newPos = {0};
    LARGE_INTEGER move = {0};
    if (!SetFilePointerEx(handle, move, &newPos, FILE_CURRENT)) {
        return (DBCOptNumber){ .code = ERR_SYSCALL_FAIL };
    }

    return (DBCOptNumber){
        .valid = true,
        .type = DBC_NUMBER_SIZE,
        .val.size = newPos.QuadPart
    };

}

ErrorCode dbc_fileDelete(strview path) {
    ErrorCode code = ERR_SUCCESS;
    DBC_SCRATCH_PUSH();

    wchar_t* widePath;
    try(dbc_utf8To16(dbc_scratchAllocator(), path.data, path.len, &widePath, NULL)) {
        goto fail;
    }

    if (!DeleteFileW(widePath)) {
        code = ERR_SYSCALL_FAIL;
        goto fail;
    }

fail:
    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_fileTruncate(DBCOptFile* file) {
    PARAM_CHECK(file, return ERR_ILLEGAL_PARAMS; );
    if (!file->valid) { return ERR_OPT_INVALID; }

    ErrorCode code = ERR_SUCCESS;

    HANDLE handle = file->data.pointer;

    if (!SetEndOfFile(handle)) {
        code = ERR_SYSCALL_FAIL;
    }

    return code;
}

size_t dbc_fileSize(strview path) {
    ErrorCode code = ERR_SUCCESS;
    DBC_SCRATCH_PUSH();

    wchar_t* widePath;
    try(dbc_utf8To16(dbc_scratchAllocator(), path.data, path.len, &widePath, NULL)) {
        goto fail;
    }

    WIN32_FILE_ATTRIBUTE_DATA data;
    if (!GetFileAttributesExW(widePath, GetFileExInfoStandard, &data)) {
        code = ERR_SYSCALL_FAIL;
        goto fail;
    }

    LARGE_INTEGER size;
    size.LowPart = data.nFileSizeLow;
    size.HighPart = data.nFileSizeHigh;

fail:
    DBC_SCRATCH_POP();
    return code ? 0 : size.QuadPart;
}

bool dbc_fileExists(strview path) {
    ErrorCode code = ERR_SUCCESS;
    DBC_SCRATCH_PUSH();

    wchar_t* widePath;
    try(dbc_utf8To16(dbc_scratchAllocator(), path.data, path.len, &widePath, NULL)) {
        goto fail;
    }

    bool exists = GetFileAttributesW(widePath) != INVALID_FILE_ATTRIBUTES;
fail:
    DBC_SCRATCH_POP();
    return code ? false : exists;
}

ErrorCode dbc_fileInfo(strview path, DBCFileInfo* finfo) {
    ErrorCode code = ERR_SUCCESS;
    DBC_SCRATCH_PUSH();

    wchar_t* widePath;
    try(dbc_utf8To16(dbc_scratchAllocator(), path.data, path.len, &widePath, NULL)) {
        goto fail;
    }

    WIN32_FILE_ATTRIBUTE_DATA data;
    if (!GetFileAttributesExW(widePath, GetFileExInfoStandard, &data)) {
        code = ERR_SYSCALL_FAIL;
        goto fail;
    }

    try(dbc_windowsTimestampToLinuxTimestamp(&data.ftCreationTime, &finfo->creationTime)) {
        goto fail;
    }

    try(dbc_windowsTimestampToLinuxTimestamp(&data.ftLastWriteTime, &finfo->lastModified)) {
        goto fail;
    }
fail:
    DBC_SCRATCH_POP();
    return code;
}

typedef struct DBCWindowsDirIter {
    DBCAllocator* allocator;
    HANDLE handle;
    WIN32_FIND_DATAW data;
    bool firstEntry;
    bool isOpen;
    char path[MAX_PATH];
} DBCWindowsDirIter;

ErrorCode dbc_dirIter(strview path, DBCDirIter** dirOut, DBCDirIterContext* nullable ctx) {
    DBCAllocator* allocator = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();

    ErrorCode code = ERR_SUCCESS;

    DBCWindowsDirIter* iter = dbc_alloc(allocator, sizeof(*iter));
    if (!iter) { return ERR_ALLOC_FAIL; }

    memset(iter, 0, sizeof(*iter));
    iter->allocator = allocator;

    DBC_SCRATCH_PUSH();

    wchar_t* widePath;
    size_t wideLen;
    try(dbc_utf8To16(dbc_scratchAllocator(), path.data, path.len, &widePath, &wideLen)) {
        return code;
    }

    if (widePath[wideLen - 1] != L'\\') {
        wchar_t* copyPath = dbc_alloc(dbc_scratchAllocator(), (wideLen + 3) * sizeof(wchar_t));
        if (!copyPath) {
            code = ERR_ALLOC_FAIL;
            goto fail;
        }

        size_t copyLen = wideLen + 1;
        memcpy(copyPath, widePath, wideLen * sizeof(wchar_t));
        copyPath[wideLen] = L'\\';
        copyPath[wideLen + 1] = L'*';
        copyPath[wideLen + 2] = 0;

        widePath = copyPath;
        wideLen = copyLen;
    }
    else {
        wchar_t* copyPath = dbc_alloc(dbc_scratchAllocator(), (wideLen + 3) * sizeof(wchar_t));
        if (!copyPath) {
            code = ERR_ALLOC_FAIL;
            goto fail;
        }

        size_t copyLen = wideLen + 1;
        memcpy(copyPath, widePath, wideLen * sizeof(wchar_t));
        copyPath[wideLen] = L'*';
        copyPath[wideLen + 1] = 0;

        widePath = copyPath;
        wideLen = copyLen;
    }

    iter->handle = FindFirstFileW(widePath, &iter->data);
    if (iter->handle == INVALID_HANDLE_VALUE) {
        code = ERR_SYSCALL_FAIL;
        goto fail;
    }

    iter->firstEntry = true;
    iter->isOpen = true;

    *dirOut = (DBCDirIter*)iter;

fail:
    DBC_SCRATCH_POP();
    if (code) {
        dbc_free(allocator, iter);
    }

    return code;
}

void dbc_dirClose(DBCDirIter* dir) {
    if (!dir) { return; }
    DBCWindowsDirIter* iter = (DBCWindowsDirIter*)dir;

    if (!iter->isOpen) { return; }

    if (iter->handle != INVALID_HANDLE_VALUE) {
        FindClose(iter->handle);
        iter->handle = INVALID_HANDLE_VALUE;
        iter->isOpen = false;
    }

    dbc_free(iter->allocator, iter);
}

ErrorCode dbc_dirNext(DBCDirIter* dir, DBCDirEntry* entryOut) {
    ErrorCode code = ERR_SUCCESS;
    DBCWindowsDirIter* iter = (DBCWindowsDirIter*)dir;

    if (!iter->firstEntry) {
        if (!FindNextFileW(iter->handle, &iter->data)) {
            DWORD err = GetLastError();

            if (err == ERROR_NO_MORE_FILES) {
                *entryOut = (DBCDirEntry){
                    .type = DBC_DIRENT_END
                };

                return ERR_SUCCESS;
            }
            else {
                return ERR_SYSCALL_FAIL;
            }
        }
    }
    else {
        iter->firstEntry = false;
    }

    while (wcscmp(iter->data.cFileName, L".") == 0 || wcscmp(iter->data.cFileName, L"..") == 0) {
        if (!FindNextFileW(iter->handle, &iter->data)) {
            DWORD err = GetLastError();

            if (err == ERROR_NO_MORE_FILES) {
                *entryOut = (DBCDirEntry){
                    .type = DBC_DIRENT_END
                };
            }
            else {
                return ERR_SYSCALL_FAIL;
            }
        }
    }

    DBC_SCRATCH_PUSH();

    char* utf8name;
    try(dbc_utf16To8(dbc_scratchAllocator(), iter->data.cFileName, -1, &utf8name, NULL)) {
        goto fail;
    }

    dbc_strncpy(entryOut->name, utf8name, sizeof(entryOut->name));

    if (iter->data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
        entryOut->type = DBC_DIRENT_DIR;
    } else if (iter->data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
        entryOut->type = DBC_DIRENT_SYMLINK;
    } else {
        entryOut->type = DBC_DIRENT_FILE;
    }

    entryOut->fileSize = ((uint64_t)iter->data.nFileSizeHigh << 32) | iter->data.nFileSizeLow;

    try(dbc_windowsTimestampToLinuxTimestamp(&iter->data.ftLastWriteTime, &entryOut->lastModified)) {
        goto fail;
    }

fail:
    DBC_SCRATCH_POP();
    return code;
}

typedef struct DBCWindowsLib {
    DBCAllocator* allocator;
    HINSTANCE instance;
} DBCWindowsLib;

ErrorCode dbc_libraryOpen(strview path, DBCLibContext* nullable ctx, DBCLibrary* libOut) {
    ErrorCode code = ERR_SUCCESS;

    DBCAllocator* alloc = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();
    DWORD loadFlags = ctx ? ctx->windows.loadFlags : 0;

    DBCWindowsLib* lib = dbc_alloc(alloc, sizeof(*lib));
    if (!lib) {
        *libOut = NULL;
        return ERR_ALLOC_FAIL;
    }

    memset(lib, 0, sizeof(*lib));
    lib->allocator = alloc;

    DBC_SCRATCH_PUSH();

    wchar_t* widePath;
    try(dbc_utf8To16(dbc_scratchAllocator(), path.data, path.len, &widePath, NULL)) {
        goto fail;
    }

    lib->instance = LoadLibraryExW(widePath, NULL, loadFlags);
    if (!lib->instance) {
        code = ERR_SYSCALL_FAIL;
        goto fail;
    }

    *libOut = lib;

fail:
    DBC_SCRATCH_POP();
    if (code) {
        dbc_free(alloc, lib);
        *libOut = NULL;
    }
    return code;
}

void dbc_libraryClose(DBCLibrary* lib) {
    if (!lib) { return; }
    DBCWindowsLib* wlib = (DBCWindowsLib*)lib;

    FreeLibrary(wlib->instance);

    DBCAllocator* alloc = wlib->allocator;
    memset(lib, 0, sizeof(*lib));
    dbc_free(alloc, wlib);
}

ErrorCode dbc_librarySymbol(DBCLibrary library, const char* name, void** symbolOut) {
    DBCWindowsLib* wlib = (DBCWindowsLib*)library;
    *symbolOut = GetProcAddress(wlib->instance, name);
    return *symbolOut ? ERR_SUCCESS : ERR_SYSCALL_FAIL;
}

ErrorCode dbc_libraryLocate(const char* name, strbuf* bufOut) {
    PARAM_CHECK(name && bufOut, return ERR_ILLEGAL_PARAMS; );

    ErrorCode code = ERR_SUCCESS;
    DBC_SCRATCH_PUSH();

    if (name[0] == '\\' || name[0] == '/') {
        name++;
    }

    wchar_t* wideName;
    size_t wideLen;
    try(dbc_utf8To16(dbc_scratchAllocator(), name, -1, &wideName, &wideLen)) {
        goto fail;
    }

    size_t len = 0;

    wchar_t pathBuf[4096] = {0};
    static const size_t pathBufSize = sizeof(pathBuf) / sizeof(pathBuf[0]) - 1;

    HMODULE hModule = GetModuleHandleW(NULL);
    if (hModule == NULL) {
        DBC_VERBOSE("GetModuleHandleW failed");
        goto method1fail;
    }

    if ((len = GetModuleFileNameW(hModule, pathBuf, (sizeof(pathBuf) / sizeof(pathBuf[0])) - 1)) == 0) {
        DBC_VERBOSE("GetModuleFileNameW failed");
        goto method1fail;
    }

    if (pathBuf[len] != L'\\' && len < pathBufSize ) {
        pathBuf[len++] = L'\\';
    }

    if (len + wideLen > pathBufSize) {
        DBC_WARN("Path buffer too small for {char*}", name);
        goto method1fail;
    }

    memcpy(pathBuf + len, wideName, wideLen * sizeof(wchar_t));

    if (PathFileExistsW(pathBuf)) {
        char* string;
        try(dbc_utf16To8(dbc_scratchAllocator(), pathBuf, -1, &string, NULL)) {
            DBC_VERBOSE("Failed to convert combined path to utf8");
            goto method1fail;
        }

        try(dbc_strbufAppend(bufOut, string)) {
            DBC_VERBOSE("Failed to append to output");
            goto method1fail;
        }

        goto found;
    }
    else {
        DBC_VERBOSE("Searched executable dir for {char*}, not found", name);
    }

method1fail:
    memset(pathBuf, 0, sizeof(pathBuf));

    if ((len = GetCurrentDirectoryW(pathBufSize, pathBuf)) <= 0) {
        DBC_VERBOSE("GetCurrentDirectoryW failed");
        goto method2fail;
    }

    if (pathBuf[len] != L'\\' && len < pathBufSize ) {
        pathBuf[len++] = L'\\';
    }

    if (len + wideLen > pathBufSize) {
        DBC_WARN("Path buffer too small for {char*}", name);
        goto method2fail;
    }

    memcpy(pathBuf + len, wideName, wideLen * sizeof(wchar_t));

    if (PathFileExistsW(pathBuf)) {
        char* string;
        try(dbc_utf16To8(dbc_scratchAllocator(), pathBuf, -1, &string, NULL)) {
            DBC_VERBOSE("Failed to convert combined path to utf8");
            goto method2fail;
        }

        try(dbc_strbufAppend(bufOut, string)) {
            DBC_VERBOSE("Failed to append to output");
            goto method2fail;
        }

        goto found;
    }
    else {
        DBC_VERBOSE("Searched cwd dir for {char*}, not found", name);
    }

method2fail:
    memset(pathBuf, 0, sizeof(pathBuf));

    if ((len = GetSystemDirectoryW(pathBuf, pathBufSize)) <= 0) {
        goto method3fail;
    }

    if (pathBuf[len] != L'\\' && len < pathBufSize ) {
        pathBuf[len++] = L'\\';
    }

    if (len + wideLen > pathBufSize) {
        DBC_WARN("Path buffer too small for {char*}", name);
        goto method3fail;
    }

    memcpy(pathBuf + len, wideName, wideLen * sizeof(wchar_t));

    if (PathFileExistsW(pathBuf)) {
        char* string;
        try(dbc_utf16To8(dbc_scratchAllocator(), pathBuf, -1, &string, NULL)) {
            DBC_VERBOSE("Failed to convert combined path to utf8");
            goto method3fail;
        }

        try(dbc_strbufAppend(bufOut, string)) {
            DBC_VERBOSE("Failed to append to output");
            goto method3fail;
        }

        goto found;
    }

method3fail:
    if ((len = GetWindowsDirectoryW(pathBuf, pathBufSize)) <= 0) {
        DBC_VERBOSE("GetWindowsDirectoryW failed");
        goto fail;
    }

    if (pathBuf[len] != L'\\' && len < pathBufSize ) {
        pathBuf[len++] = L'\\';
    }

    if (len + wideLen > pathBufSize) {
        DBC_WARN("Path buffer too small for {char*}", name);
        goto fail;
    }

    memcpy(pathBuf + len, wideName, wideLen * sizeof(wchar_t));

    if (PathFileExistsW(pathBuf)) {
        char* string;
        try(dbc_utf16To8(dbc_scratchAllocator(), pathBuf, -1, &string, NULL)) {
            DBC_VERBOSE("Failed to convert combined path to utf8");
            goto fail;
        }

        try(dbc_strbufAppend(bufOut, string)) {
            DBC_VERBOSE("Failed to append to output");
            goto fail;
        }

        goto found;
    }

fail:
    DBC_SCRATCH_POP();
    return ERR_FILE_NOT_FOUND;
found:
    DBC_SCRATCH_POP();
    return ERR_SUCCESS;
}

ErrorCode dbc_executableLocate(const char* name, strbuf* bufOut) {
    PARAM_CHECK(name && bufOut, return ERR_ILLEGAL_PARAMS; );

    ErrorCode code = ERR_SUCCESS;
    DBC_SCRATCH_PUSH();

    if (name[0] == '\\' || name[0] == '/') {
        name++;
    }

    wchar_t* wideName;
    size_t wideLen;
    try(dbc_utf8To16(dbc_scratchAllocator(), name, -1, &wideName, &wideLen)) {
        goto fail;
    }

    wchar_t pathBuf[4096] = {0};
    static const size_t pathBufSize = sizeof(pathBuf) / sizeof(pathBuf[0]) - 1;

    // Try SearchPathW first - this is the proper API for PATH-based executable search
    DWORD searchResult = SearchPathW(NULL,      // Search in PATH environment variable
                                  wideName,   // File to locate
                                  L".exe",    // Default extension
                                  pathBufSize, // Buffer size
                                  pathBuf,    // Result buffer
                                  NULL);      // Don't need file component

    if (searchResult > 0 && searchResult <= pathBufSize) {
        // SearchPath found the executable
        char* string;
        try(dbc_utf16To8(dbc_scratchAllocator(), pathBuf, -1, &string, NULL)) {
            DBC_VERBOSE("Failed to convert path to utf8");
            goto fail;
        }

        try(dbc_strbufAppend(bufOut, string)) {
            DBC_VERBOSE("Failed to append to output");
            goto fail;
        }

        goto found;
    }

    // If SearchPath fails, fall back to manual locations

    // 1. Check in the executable directory
    size_t len = 0;
    HMODULE hModule = GetModuleHandleW(NULL);
    if (hModule != NULL) {
        if ((len = GetModuleFileNameW(hModule, pathBuf, pathBufSize)) > 0) {
            // Find the last backslash to get just the directory
            wchar_t* lastSlash = wcsrchr(pathBuf, L'\\');
            if (lastSlash != NULL) {
                *(lastSlash + 1) = L'\0';
                len = wcslen(pathBuf);

                // Make sure there's room
                if (len + wideLen + 4 <= pathBufSize) {  // +4 for ".exe"
                    wcscpy(pathBuf + len, wideName);

                    // Add .exe if not already present
                    if (wcslen(wideName) < 4 || _wcsicmp(wideName + wcslen(wideName) - 4, L".exe") != 0) {
                        wcscat(pathBuf, L".exe");
                    }

                    if (PathFileExistsW(pathBuf)) {
                        char* string;
                        try(dbc_utf16To8(dbc_scratchAllocator(), pathBuf, -1, &string, NULL)) {
                            goto check_current_dir;
                        }

                        try(dbc_strbufAppend(bufOut, string)) {
                            goto check_current_dir;
                        }

                        goto found;
                    }
                }
            }
        }
    }

check_current_dir:
    // 2. Check current working directory
    memset(pathBuf, 0, sizeof(pathBuf));
    if ((len = GetCurrentDirectoryW(pathBufSize, pathBuf)) > 0) {
        if (pathBuf[len-1] != L'\\' && len < pathBufSize) {
            pathBuf[len] = L'\\';
            pathBuf[len+1] = L'\0';
            len++;
        }

        if (len + wideLen + 4 <= pathBufSize) {
            wcscpy(pathBuf + len, wideName);

            // Add .exe if not already present
            if (wcslen(wideName) < 4 || _wcsicmp(wideName + wcslen(wideName) - 4, L".exe") != 0) {
                wcscat(pathBuf, L".exe");
            }

            if (PathFileExistsW(pathBuf)) {
                char* string;
                try(dbc_utf16To8(dbc_scratchAllocator(), pathBuf, -1, &string, NULL)) {
                    goto check_system_dir;
                }

                try(dbc_strbufAppend(bufOut, string)) {
                    goto check_system_dir;
                }

                goto found;
            }
        }
    }

check_system_dir:
    // 3. Check System directory
    memset(pathBuf, 0, sizeof(pathBuf));
    if ((len = GetSystemDirectoryW(pathBuf, pathBufSize)) > 0) {
        if (pathBuf[len-1] != L'\\' && len < pathBufSize) {
            pathBuf[len] = L'\\';
            pathBuf[len+1] = L'\0';
            len++;
        }

        if (len + wideLen + 4 <= pathBufSize) {
            wcscpy(pathBuf + len, wideName);

            // Add .exe if not already present
            if (wcslen(wideName) < 4 || _wcsicmp(wideName + wcslen(wideName) - 4, L".exe") != 0) {
                wcscat(pathBuf, L".exe");
            }

            if (PathFileExistsW(pathBuf)) {
                char* string;
                try(dbc_utf16To8(dbc_scratchAllocator(), pathBuf, -1, &string, NULL)) {
                    goto check_windows_dir;
                }

                try(dbc_strbufAppend(bufOut, string)) {
                    goto check_windows_dir;
                }

                goto found;
            }
        }
    }

check_windows_dir:
    // 4. Check Windows directory
    memset(pathBuf, 0, sizeof(pathBuf));
    if ((len = GetWindowsDirectoryW(pathBuf, pathBufSize)) > 0) {
        if (pathBuf[len-1] != L'\\' && len < pathBufSize) {
            pathBuf[len] = L'\\';
            pathBuf[len+1] = L'\0';
            len++;
        }

        if (len + wideLen + 4 <= pathBufSize) {
            wcscpy(pathBuf + len, wideName);

            // Add .exe if not already present
            if (wcslen(wideName) < 4 || _wcsicmp(wideName + wcslen(wideName) - 4, L".exe") != 0) {
                wcscat(pathBuf, L".exe");
            }

            if (PathFileExistsW(pathBuf)) {
                char* string;
                try(dbc_utf16To8(dbc_scratchAllocator(), pathBuf, -1, &string, NULL)) {
                    goto fail;
                }

                try(dbc_strbufAppend(bufOut, string)) {
                    goto fail;
                }

                goto found;
            }
        }
    }

fail:
    DBC_SCRATCH_POP();
    return ERR_FILE_NOT_FOUND;
found:
    DBC_SCRATCH_POP();
    return ERR_SUCCESS;
}
