#include "dbc/system/os.h"
#include "dbc/platform/linux/system/os.h"
#include "dbc/core/log.h"
#include "dbc/system/file.h"

CPPGUARD

const char* dbc_errnoMsg(long errnum) {
    if (errnum < 0) {
        errnum = -errnum;
    }

    switch (errnum) {
        case EPERM: return "Operation not permitted";
        case ENOENT: return "No such file or directory";
        case ESRCH: return "No such process";
        case EINTR: return "Interrupted system call";
        case EIO: return "I/O error";
        case ENXIO: return "No such device or address";
        case E2BIG: return "Argument list too long";
        case ENOEXEC: return "Exec format error";
        case EBADF: return "Bad file number";
        case ECHILD: return "No child processes";
        case EAGAIN: return "Try again | Operation would block";
        case ENOMEM: return "Out of memory";
        case EACCES: return "Permission denied";
        case EFAULT: return "Bad address";
        case ENOTBLK: return "Block device required";
        case EBUSY: return "Device or resource busy";
        case EEXIST: return "File exists";
        case EXDEV: return "Cross-device link";
        case ENODEV: return "No such device";
        case ENOTDIR: return "Not a directory";
        case EISDIR: return "Is a directory";
        case EINVAL: return "Invalid argument";
        case ENFILE: return "File table overflow";
        case EMFILE: return "Too many open files";
        case ENOTTY: return "Not a typewriter";
        case ETXTBSY: return "Text file busy";
        case EFBIG: return "File too large";
        case ENOSPC: return "No space left on device";
        case ESPIPE: return "Illegal seek";
        case EROFS: return "Read-only file system";
        case EMLINK: return "Too many links";
        case EPIPE: return "Broken pipe";
        case EDOM: return "Math argument out of domain of func";
        case ERANGE: return "Math result not representable";
        case EDEADLK: return "Resource deadlock would occur";
        case ENAMETOOLONG: return "File name too long";
        case ENOLCK: return "No record locks available";
        case ENOSYS: return "Function not implemented";
        case ENOTEMPTY: return "Directory not empty";
        case ELOOP: return "Too many symbolic links encountered";
        case ENOMSG: return "No message of desired type";
        case EIDRM: return "Identifier removed";
        case ECHRNG: return "Channel number out of range";
        case EL2NSYNC: return "Level 2 not synchronized";
        case EL3HLT: return "Level 3 halted";
        case EL3RST: return "Level 3 reset";
        case ELNRNG: return "Link number out of range";
        case EUNATCH: return "Protocol driver not attached";
        case ENOCSI: return "No CSI structure available";
        case EL2HLT: return "Level 2 halted";
        case EBADE: return "Invalid exchange";
        case EBADR: return "Invalid request descriptor";
        case EXFULL: return "Exchange full";
        case ENOANO: return "No anode";
        case EBADRQC: return "Invalid request code";
        case EBADSLT: return "Invalid slot";
        case EBFONT: return "Bad font file format";
        case ENOSTR: return "Device not a stream";
        case ENODATA: return "No data available";
        case ETIME: return "Timer expired";
        case ENOSR: return "Out of streams resources";
        case ENONET: return "Machine is not on the network";
        case ENOPKG: return "Package not installed";
        case EREMOTE: return "Object is remote";
        case ENOLINK: return "Link has been severed";
        case EADV: return "Advertise error";
        case ESRMNT: return "Srmount error";
        case ECOMM: return "Communication error on send";
        case EPROTO: return "Protocol error";
        case EMULTIHOP: return "Multihop attempted";
        case EDOTDOT: return "RFS specific error";
        case EBADMSG: return "Not a data message";
        case EOVERFLOW: return "Value too large for defined data type";
        case ENOTUNIQ: return "Name not unique on network";
        case EBADFD: return "File descriptor in bad state";
        case EREMCHG: return "Remote address changed";
        case ELIBACC: return "Can not access a needed shared library";
        case ELIBBAD: return "Accessing a corrupted shared library";
        case ELIBSCN: return ".lib section in a.out corrupted";
        case ELIBMAX: return "Attempting to link in too many shared libraries";
        case ELIBEXEC: return "Cannot exec a shared library directly";
        case EILSEQ: return "Illegal byte sequence";
        case ERESTART: return "Interrupted system call should be restarted";
        case ESTRPIPE: return "Streams pipe error";
        case EUSERS: return "Too many users";
        case ENOTSOCK: return "Socket operation on non-socket";
        case EDESTADDRREQ: return "Destination address required";
        case EMSGSIZE: return "Message too long";
        case EPROTOTYPE: return "Protocol wrong type for socket";
        case ENOPROTOOPT: return "Protocol not available";
        case EPROTONOSUPPORT: return "Protocol not supported";
        case ESOCKTNOSUPPORT: return "Socket type not supported";
        case EOPNOTSUPP: return "Operation not supported on transport endpoint";
        case EPFNOSUPPORT: return "Protocol family not supported";
        case EAFNOSUPPORT: return "Address family not supported by protocol";
        case EADDRINUSE: return "Address already in use";
        case EADDRNOTAVAIL: return "Cannot assign requested address";
        case ENETDOWN: return "Network is down";
        case ENETUNREACH: return "Network is unreachable";
        case ENETRESET: return "Network dropped connection because of reset";
        case ECONNABORTED: return "Software caused connection abort";
        case ECONNRESET: return "Connection reset by peer";
        case ENOBUFS: return "No buffer space available";
        case EISCONN: return "Transport endpoint is already connected";
        case ENOTCONN: return "Transport endpoint is not connected";
        case ESHUTDOWN: return "Cannot send after transport endpoint shutdown";
        case ETOOMANYREFS: return "Too many references: cannot splice";
        case ETIMEDOUT: return "Connection timed out";
        case ECONNREFUSED: return "Connection refused";
        case EHOSTDOWN: return "Host is down";
        case EHOSTUNREACH: return "No route to host";
        case EALREADY: return "Operation already in progress";
        case EINPROGRESS: return "Operation now in progress";
        case ESTALE: return "Stale NFS file handle";
        case EUCLEAN: return "Structure needs cleaning";
        case ENOTNAM: return "Not a XENIX named type file";
        case ENAVAIL: return "No XENIX semaphores available";
        case EISNAM: return "Is a named type file";
        case EREMOTEIO: return "Remote I/O error";
        case EDQUOT: return "Quota exceeded";
        case ENOMEDIUM: return "No medium found";
        case EMEDIUMTYPE: return "Wrong medium type";
        case ECANCELED: return "Operation Canceled";
        case ENOKEY: return "Required key not available";
        case EKEYEXPIRED: return "Key has expired";
        case EKEYREVOKED: return "Key has been revoked";
        case EKEYREJECTED: return "Key was rejected by service";
        case EOWNERDEAD: return "Owner died";
        case ENOTRECOVERABLE: return "State not recoverable";
        case ERFKILL: return "Operation not possible due to RF-kill";
        default: return "Not a valid error code";
    }
}


#if DBC_CUSTOM_POSIX

thread_local long errno;

#if DBC_GNU_INLINE_ASM
long syscall0(long n) {
    unsigned long ret;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n) : "rcx", "r11", "memory");

    if ((long)ret < 0) {
        errno = -(long)ret;
        return -1;
    }

    return (long)ret;
}


long syscall1(long n, long a1) {
    unsigned long ret;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1) : "rcx", "r11", "memory");

    if ((long)ret < 0) {
        errno = -(long)ret;
        return -1;
    }

    return (long)ret;
}

long syscall2(long n, long a1, long a2) {
    unsigned long ret;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2) : "rcx", "r11", "memory");

    if ((long)ret < 0) {
        errno = -(long)ret;
        return -1;
    }

    return (long)ret;
}

long syscall3(long n, long a1, long a2, long a3) {
    unsigned long ret;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3) : "rcx", "r11", "memory");

    if ((long)ret < 0) {
        errno = -(long)ret;
        return -1;
    }

    return (long)ret;
}

long syscall4(long n, long a1, long a2, long a3, long a4) {
    unsigned long ret;
    register long r10 __asm__("r10") = a4;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10): "rcx", "r11", "memory");

    if ((long)ret < 0) {
        errno = -(long)ret;
        return -1;
    }

    return (long)ret;
}

long syscall5(long n, long a1, long a2, long a3, long a4, long a5) {
    unsigned long ret;
    register long r10 __asm__("r10") = a4;
    register long r8 __asm__("r8") = a5;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10), "r"(r8) : "rcx", "r11", "memory");

    if ((long)ret < 0) {
        errno = -(long)ret;
        return -1;
    }

    return (long)ret;
}

long syscall6(long n, long a1, long a2, long a3, long a4, long a5, long a6) {
    unsigned long ret;
    register long r10 __asm__("r10") = a4;
    register long r8 __asm__("r8") = a5;
    register long r9 __asm__("r9") = a6;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10), "r"(r8), "r"(r9) : "rcx", "r11", "memory");

    if ((long)ret < 0) {
        errno = -(long)ret;
        return -1;
    }

    return (long)ret;
}

#endif


int dbc_pipe(int fd[2]) {
    return syscall1(SYSCALL_PIPE, (long)fd);
}

long dbc_fcntl(int fd, int cmd, ...) {
    va_list args;
    va_start(args, cmd);

    int extra;
    int returnval;

    switch(cmd) {
        case F_SETFD:
            extra = va_arg(args, int);
            returnval = syscall3(SYSCALL_FCNTL, cmd, fd, extra);
            break;
        case F_GETFD:
            returnval = syscall2(SYSCALL_FCNTL, cmd, fd);
            break;
        default:
            errno = ENOSYS;
            break;
    }

    va_end(args);
    return returnval;
}

pid_t dbc_fork(void) {
    return syscall0(SYSCALL_FORK);
}

long dbc_close(int fd) {
    return syscall1(SYSCALL_CLOSE, fd);
}

long dbc_write(int fd, const void* buf, size_t count) {
    return syscall3(SYSCALL_WRITE, fd, (long)buf, (long)count);
}

long dbc_read(int fd, void* buf, size_t count) {
    return syscall3(SYSCALL_READ, fd, (long)buf, (long)count);
}

void* dbc_mmap(void* addr, size_t length, int prot, int flags, int fd, long offset) {
    long retaddr = syscall6(SYSCALL_MMAP, (long)addr, length, prot, flags, fd, offset);
    if (retaddr < 0) {
        return MAP_FAILED;
    }

    return (void*)retaddr;
}

long dbc_munmap(void* addr, size_t length) {
    return syscall2(SYSCALL_MUNMAP, (long)addr, (long)length);
}

long dbc_waitpid(pid_t pid, int* status, int options) {
    return syscall4(SYSCALL_WAIT4, pid, (long)status, options, 0);
}

long dbc_dup2(int oldfd, int newfd) {
    return syscall2(SYSCALL_DUP2, oldfd, newfd);
}

long dbc_execve(const char* path, char* const argv[], char* const envp[]) {
    return syscall3(SYSCALL_EXECVE, (long)path, (long)argv, (long)envp);
}

pid_t dbc_getpid(void) {
    return syscall0(SYSCALL_GETPID);
}

DBC_NORETURN void dbc_exit(int code) noexcept {
    syscall1(SYSCALL_EXIT, code);
}
#else
DBC_NORETURN void dbc_exit(int code) noexcept {
    exit(code);
}
#endif







DBCOptNumber dbc_stdoutWrite(const char* buf, size_t amt) {
    ssize_t res = dbc_write(STDOUT_FILENO, buf, amt);

    if (res < 0) {
        return (DBCOptNumber){ .code = ERR_SYSCALL_FAIL };
    }
    else {
        return (DBCOptNumber){
            .valid = true,
            .type = DBC_NUMBER_SIZE,
            .val.size = res
        };
    }
}

DBCOptNumber dbc_stderrWrite(const char* buf, size_t amt) {
    ssize_t res = dbc_write(STDERR_FILENO, buf, amt);

    if (res < 0) {
        return (DBCOptNumber){ .code = ERR_SYSCALL_FAIL };
    }
    else {
        return (DBCOptNumber){
            .valid = true,
            .type = DBC_NUMBER_SIZE,
            .val.size = res
        };
    }
}

DBCOptNumber dbc_stdinRead(char* buf, size_t amt) {
    ssize_t res = dbc_read(STDIN_FILENO, buf, amt);

    if (res < 0) {
        return (DBCOptNumber){ .code = ERR_SYSCALL_FAIL };
    }
    else {
        return (DBCOptNumber){
            .valid = true,
            .type = DBC_NUMBER_SIZE,
            .val.size = res
        };
    }

}


void* dbc_pageAlloc(size_t count) {
    void* mem = dbc_mmap(NULL, dbc_pageSize() * count, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);

    if (mem == MAP_FAILED) {
        return NULL;
    }

    DBCLinuxPageHeader* info = mem;
    info->count = count;
    info->next = NULL;

    return info + 1;
}

size_t dbc_pageSize(void) {
    return DBC_PAGESIZE;
}

void dbc_pageFreeChain(DBCLinuxPageHeader* info) {
    if (info->next) {
        dbc_pageFreeChain(info->next);
    }

    if (dbc_munmap(info, info->count * dbc_pageSize()) < 0) {
        DBC_ERROR("Failed to munmap: {long}: {char*}", errno, dbc_errnoMsg(errno));
    }
}

void dbc_pageFree(void* pages) {
    DBCLinuxPageHeader* info = pages;
    info--;

    dbc_pageFreeChain(info);
}

void dbc_pageChain(void* start, void* next) {
    DBCLinuxPageHeader* p1 = start;
    DBCLinuxPageHeader* p2 = next;

    p1--;
    p2--;

    while(p1->next) {
        p1 = p1->next;
    }

    p1->next = p2;
}

void* dbc_pageNext(void* page) {
    DBCLinuxPageHeader* info = page;
    info--;
    
    DBCLinuxPageHeader* next = info->next;
    return next ? next + 1 : NULL;
}

void* dbc_pageByIndex(void* page, size_t index) {
    void* cur = page;

    for(size_t i = 0; i < index; i++) {
        if (!cur) { return NULL; }

        cur = dbc_pageNext(cur);
    }

    return cur;
}

size_t dbc_pageAllocCount(void* page) {
    DBCLinuxPageHeader* info = page;
    info--;
    return info->count;
}



size_t dbc_pageOverhead(void) {
    return sizeof(DBCLinuxPageHeader);
}

void* dbc_pageHeader(void* page) {
    DBCLinuxPageHeader* info = page;
    info--;

    return info;
}

#if DBC_CUSTOM_POSIX
const char** dbc_getEnvp(void) { return NULL; }
const char* dbc_getEnv(const char* name) { return NULL; }
#else

#if DBC_LIBRARY_MUSL_PRESENT
extern char** environ;
#endif

const char** dbc_getEnvp(void) {
#if DBC_LIBRARY_MUSL_PRESENT
    return (const char**)environ;
#else
    return (const char**)__environ;
#endif
}

const char* dbc_getEnv(const char* name) {
#if DBC_CUSTOM_POSIX
    return NULL;
#else
    return getenv(name);
#endif
}
#endif


typedef struct {
    DBCAllocator* alloc;
    int parentToChild[2];
    int childToParent[2];
    pid_t pid;
    int retcode;
    bool readable;
    bool writable;
    bool blocking;
} LinuxProcess;

static DBCOptNumber __dbc_processRead(DBCOptProc* process, void* buf, size_t maxRead) {
    LinuxProcess* proc = process->data.pointer;

    if (proc->pid == 0) {
        // Child
        long result = dbc_read(proc->parentToChild[0], buf, maxRead);
        return result >= 0 ?
            (DBCOptNumber){.valid = true, .type = DBC_NUMBER_SIZE, .val.size = result} :
            (DBCOptNumber){ .code = ERR_SYSCALL_FAIL };
    }
    else {
        // Parent
        long result = dbc_read(proc->childToParent[0], buf, maxRead);

        if (result == -1) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                return (DBCOptNumber){
                    .valid = true,
                    .type = DBC_NUMBER_SIZE,
                    .val.size = 0
                };
            }
            else {
                return (DBCOptNumber){ .code = ERR_SYSCALL_FAIL };
            }
        }
        else if (result == 0) {
            return (DBCOptNumber){ .code = ERR_STREAM_CLOSED };
        }
        else {
            return (DBCOptNumber){
                .valid = true,
                .code = ERR_SUCCESS,
                .val.size = result
            };
        }
    }
}

DBCOptNumber __dbc_processWrite(DBCOptProc* process, const void* data, size_t bytes) {
    LinuxProcess* proc = process->data.pointer;

    if (proc->pid == 0) {
        // Child
        long result = dbc_write(proc->childToParent[1], data, bytes);
        return result >= 0 ?
            (DBCOptNumber){ .valid = true, .type = DBC_NUMBER_SIZE, .val.size = result } :
            (DBCOptNumber){ .code = ERR_SYSCALL_FAIL };
    }
    else {
        // Parent
        long result = dbc_write(proc->parentToChild[1], data, bytes);

        if (result == -1) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                return (DBCOptNumber){
                    .valid = true,
                    .code = ERR_SUCCESS,
                    .val.size = 0
                };
            }
            else {
                return (DBCOptNumber){ .code = ERR_SYSCALL_FAIL };
            }
        }
        else if (result == 0) {
            return (DBCOptNumber){ .code = ERR_STREAM_CLOSED };
        }
        else {
            return (DBCOptNumber){
                .valid = true,
                .code = ERR_SUCCESS,
                .val.size = result
            };
        }
    }
}

void dbc_processClose(DBCOptProc* process) {
    if (!process->valid) { return; }

    LinuxProcess* proc = process->data.pointer;

    if (proc->pid == 0) {
        // Child
        dbc_exit(0);
    }
    else {
        // Parent

        if (proc->readable) {
            dbc_close(proc->childToParent[0]);
            proc->childToParent[0] = -1;
        }

        if (proc->writable) {
            dbc_close(proc->parentToChild[1]);
            proc->parentToChild[1] = -1;
        }

        dbc_free(proc->alloc, proc);
    }

    memset(process, 0, sizeof(*process));
    process->code = ERR_OPT_INVALID;
}

bool __dbc_processIsOpen(DBCOptProc* proc) {
    return proc->valid;
}

DBCOptProc dbc_processSpawn(const char* exec, const char** nullable args, DBCProcessCTX* nullable ctx) {
    ErrorCode code;
    DBCAllocator* alloc = ctx && ctx->alloc ? ctx->alloc : dbc_globalAllocator();
    bool writable = ctx ? ctx->isWritable : false;
    bool readable = ctx ? ctx->isReadable : true;
    bool blocking = ctx ? ctx->isBlocking : true;
    bool waitExit = ctx ? ctx->waitForExit : true;
    bool checkPath = ctx ? ctx->checkPath : true;

    PARAM_CHECK(exec && (readable || writable),
        return (DBCOptProc){ .code = ERR_ILLEGAL_PARAMS };
    )

    if (!alloc) { 
        return (DBCOptProc){ .code = ERR_NO_ALLOCATOR };
    }

    DBC_ASSERT(dbc_notScratch(alloc), "It is illegal to pass the scratch allocator into functions");

    strbuf realExec = dbc_strbufStack(4096);

    if ((code = dbc_executableLocate(exec, &realExec)) != ERR_SUCCESS) {
        DBC_ERROR("dbc_processSpawn: Failed to locate executable: {char*}", exec);
        return (DBCOptProc){ .code = code };
    }
    else {
        DBC_VERBOSE("dbc_processSpawn: Located {char*} -> {char*}", exec, realExec.data);
    }

    const char* fullArgv[1024] = {0};
    size_t index = 1;

    fullArgv[0] = realExec.data;

    while(args && *args) {
        fullArgv[index] = *args;
        index++;
        args++;
        
        if (index == sizeof(fullArgv) / sizeof(fullArgv[0]) - 2) {
            return (DBCOptProc){ .code = ERR_INSUFFICIENT_SPACE };
        }
    }
    

    if (!alloc) { return (DBCOptProc){ .code = ERR_NO_ALLOCATOR }; }

    LinuxProcess* proc = dbc_alloc(alloc, sizeof(LinuxProcess));
    if (!proc) { return (DBCOptProc){ .code = ERR_ALLOC_FAIL }; }

    memset(proc, 0, sizeof(*proc));

    proc->alloc = alloc;
    proc->readable = readable;
    proc->writable = writable;
    proc->blocking = blocking;
    proc->childToParent[0] = -1;
    proc->childToParent[1] = -1;
    proc->parentToChild[0] = -1;
    proc->parentToChild[1] = -1;

    if (readable) {
        if (dbc_pipe(proc->childToParent) < 0) {
            DBC_ERROR("dbc_processSpawn: Failed to create read pipe: {long}: {char*}", errno, dbc_errnoMsg(errno));
            code = ERR_SYSCALL_FAIL;
            goto error;
        }

        if (!blocking) {
            long flags1 = -1;
            long flags2 = -1;

            if (proc->childToParent[1] != -1) { flags1 = dbc_fcntl(proc->childToParent[1], F_GETFL); }
            if (proc->childToParent[0] != -1) { flags2 = dbc_fcntl(proc->childToParent[0], F_GETFL); }

            if (flags1 == -1 || flags2 == -1) {
                DBC_ERROR("dbc_processSpawn: Failed to retrieve pipe flags: {long}: {char*}", errno, dbc_errnoMsg(errno));
                code = ERR_SYSCALL_FAIL;
                goto error;
            }

            flags1 |= O_NONBLOCK;
            flags2 |= O_NONBLOCK;

            long set1 = dbc_fcntl(proc->childToParent[0], F_SETFL, flags1);
            long set2 = dbc_fcntl(proc->childToParent[1], F_SETFL, flags2);

            if (set1 == -1 || set2 == -1) {
                DBC_ERROR("dbc_processSpawn: Failed to set read pipe to non-blocking: {long}: {char*}", errno, dbc_errnoMsg(errno));
                code = ERR_SYSCALL_FAIL;
                goto error;
            }

            DBC_VERBOSE("Setting child process {char*} as non-blocking reads", exec);
        }
    }

    if (writable) {
        if (dbc_pipe(proc->parentToChild) < 0) {
            DBC_ERROR("dbc_procesSpawn: Failed to create write pipe: {long}: {char*}", errno, dbc_errnoMsg(errno));
            code = ERR_SYSCALL_FAIL;
            goto error;
        }

        if (!blocking) {
            long flags1 = -1;
            long flags2 = -1;

            if (proc->parentToChild[0]) { flags1 = dbc_fcntl(proc->parentToChild[0], F_GETFL); }
            if (proc->parentToChild[1]) { flags2 = dbc_fcntl(proc->parentToChild[1], F_GETFL); }

            if (flags1 == -1 || flags2 == -1) {
                DBC_ERROR("dbc_processSpawn: Failed to retriev pipe flags: {long}: {char*}", errno, dbc_errnoMsg(errno));
                code = ERR_SYSCALL_FAIL;
                goto error;
            }

            flags1 |= O_NONBLOCK;
            flags2 |= O_NONBLOCK;

            long set1 = dbc_fcntl(proc->parentToChild[0], F_SETFL, flags1);
            long set2 = dbc_fcntl(proc->parentToChild[1], F_SETFL, flags2);

            if (set1 == -1 || set2 == -1) {
                DBC_ERROR("dbc_processSpawn: Failed to set write pipe to non-blocking: {long}: {char*}", errno, dbc_errnoMsg(errno));
                code = ERR_SYSCALL_FAIL;
                goto error;
            }

            DBC_VERBOSE("Setting child process {char*} as non-blocking writes", exec);
        }
    }

    if ((proc->pid = dbc_fork()) < 0) {
        DBC_ERROR("dbc_processSpawn: Failed to fork: {long}: {char*}", errno, dbc_errnoMsg(errno));
        code = ERR_SYSCALL_FAIL;
        goto error;
    } 

    if (proc->pid == 0) {
        // Child

        DBC_VERBOSE("dbc_processSpawn: {char*} Child proc is pid: {long}", realExec.data, dbc_getpid());

        if (proc->parentToChild[1]) { dbc_close(proc->parentToChild[1]); }
        if (proc->childToParent[0]) { dbc_close(proc->childToParent[0]); }
        proc->parentToChild[1] = -1;
        proc->childToParent[0] = -1;

        if (proc->writable) {
            long result;
            while ((result = dbc_dup2(proc->parentToChild[0], STDIN_FILENO)) == -EBUSY);

            if (result < 0) {
                DBC_ERROR("dbc_processSpawn: Child failed to redirect stdin: {long}: {char*}", errno, dbc_errnoMsg(errno));
                dbc_exit(10);
            }
        }

        if (proc->readable) {
            long result;
            while ((result = dbc_dup2(proc->childToParent[1], STDOUT_FILENO)) == -EBUSY);

            if (errno < 0) {
                DBC_ERROR("dbc_processSpawn: Child failed to redirect stdout: {long}: {char*}", errno, dbc_errnoMsg(errno));
                dbc_exit(20);
            }
        }
       
        // At this point, we can't send anything to stdout
        if (dbc_execve(realExec.data, (char* const*)fullArgv, (char* const*)dbc_getEnvp()) < 0) {
            dbc_exit(30);
        }
    }
    else {
        // Parent

        if(proc->parentToChild[0]) { dbc_close(proc->parentToChild[0]); }
        if(proc->childToParent[1]) { dbc_close(proc->childToParent[1]); }
        proc->parentToChild[0] = -1;
        proc->parentToChild[1] = -1;
    }
    
    
    if (proc->pid != 0 && waitExit) {
        int status;

        if (dbc_waitpid(proc->pid, &status, WUNTRACED) < 0) {
            DBC_ERROR("dbc_processSpawn: Failed to wait on child: {long}: {char*}", errno, dbc_errnoMsg(errno));
            code = ERR_SYSCALL_FAIL;
            goto error;
        }

        proc->retcode = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
    }

    return (DBCOptProc){
        .valid = true,
        .code = ERR_SUCCESS,
        .data.pointer = proc,
        .read = __dbc_processRead,
        .write = __dbc_processWrite,
        .close = dbc_processClose,
        .isOpen = __dbc_processIsOpen,
    };

error:
    if (readable) {
        dbc_close(proc->childToParent[0]);
        dbc_close(proc->childToParent[1]);
    }

    if (writable) {
        dbc_close(proc->parentToChild[0]);
        dbc_close(proc->parentToChild[1]);
    }

    dbc_free(alloc, proc);    
    return (DBCOptProc){ .code = code };
}

int dbc_processReturnCode(DBCOptProc* process) {
    if (!process) { return -1; }
    return process->valid ? ((LinuxProcess*)process->data.pointer)->retcode : -1;
}

void dbc_processCloseStdin(DBCOptProc* process) {
    if (!process || !process->valid) { return; }

    LinuxProcess* proc = (LinuxProcess*)process->data.pointer;
    if (proc && proc->parentToChild[0] != -1) {
        dbc_close(proc->parentToChild[0]);
        proc->parentToChild[0] = -1;
    }
}

int dbc_processExec(const char* exec, const char** nullable args) {
    DBCProcessCTX ctx = {
        .alloc = NULL,
        .isBlocking = true,
        .isReadable = true,
        .isWritable = false,
        .waitForExit = true
    };

    DBCOptProc proc = dbc_processSpawn(exec, args, &ctx);

    if (!proc.valid) { return -1; }

    int code = dbc_processReturnCode(&proc);
    dbc_processClose(&proc);

    return code;
}


CPPEND