#ifndef DBC_OS_LINUX_H
#define DBC_OS_LINUX_H

#include "dbc/core/core.h"

#if DBC_CUSTOM_POSIX

extern thread_local long errno;

#define EPERM            1      /* Operation not permitted */
#define ENOENT           2      /* No such file or directory */
#define ESRCH            3      /* No such process */
#define EINTR            4      /* Interrupted system call */
#define EIO              5      /* I/O error */
#define ENXIO            6      /* No such device or address */
#define E2BIG            7      /* Argument list too long */
#define ENOEXEC          8      /* Exec format error */
#define EBADF            9      /* Bad file number */
#define ECHILD          10      /* No child processes */
#define EAGAIN          11      /* Try again */
#define EWOULDBLOCK EAGAIN      /* Operation would block */
#define ENOMEM          12      /* Out of memory */
#define EACCES          13      /* Permission denied */
#define EFAULT          14      /* Bad address */
#define ENOTBLK         15      /* Block device required */
#define EBUSY           16      /* Device or resource busy */
#define EEXIST          17      /* File exists */
#define EXDEV           18      /* Cross-device link */
#define ENODEV          19      /* No such device */
#define ENOTDIR         20      /* Not a directory */
#define EISDIR          21      /* Is a directory */
#define EINVAL          22      /* Invalid argument */
#define ENFILE          23      /* File table overflow */
#define EMFILE          24      /* Too many open files */
#define ENOTTY          25      /* Not a typewriter */
#define ETXTBSY         26      /* Text file busy */
#define EFBIG           27      /* File too large */
#define ENOSPC          28      /* No space left on device */
#define ESPIPE          29      /* Illegal seek */
#define EROFS           30      /* Read-only file system */
#define EMLINK          31      /* Too many links */
#define EPIPE           32      /* Broken pipe */
#define EDOM            33      /* Math argument out of domain of func */
#define ERANGE          34      /* Math result not representable */

#define	EDEADLK		35	/* Resource deadlock would occur */
#define	ENAMETOOLONG	36	/* File name too long */
#define	ENOLCK		37	/* No record locks available */
#define	ENOSYS		38	/* Function not implemented */
#define	ENOTEMPTY	39	/* Directory not empty */
#define	ELOOP		40	/* Too many symbolic links encountered */
#define	ENOMSG		42	/* No message of desired type */
#define	EIDRM		43	/* Identifier removed */
#define	ECHRNG		44	/* Channel number out of range */
#define	EL2NSYNC	45	/* Level 2 not synchronized */
#define	EL3HLT		46	/* Level 3 halted */
#define	EL3RST		47	/* Level 3 reset */
#define	ELNRNG		48	/* Link number out of range */
#define	EUNATCH		49	/* Protocol driver not attached */
#define	ENOCSI		50	/* No CSI structure available */
#define	EL2HLT		51	/* Level 2 halted */
#define	EBADE		52	/* Invalid exchange */
#define	EBADR		53	/* Invalid request descriptor */
#define	EXFULL		54	/* Exchange full */
#define	ENOANO		55	/* No anode */
#define	EBADRQC		56	/* Invalid request code */
#define	EBADSLT		57	/* Invalid slot */

#define	EDEADLOCK	EDEADLK

#define	EBFONT		59	/* Bad font file format */
#define	ENOSTR		60	/* Device not a stream */
#define	ENODATA		61	/* No data available */
#define	ETIME		62	/* Timer expired */
#define	ENOSR		63	/* Out of streams resources */
#define	ENONET		64	/* Machine is not on the network */
#define	ENOPKG		65	/* Package not installed */
#define	EREMOTE		66	/* Object is remote */
#define	ENOLINK		67	/* Link has been severed */
#define	EADV		68	/* Advertise error */
#define	ESRMNT		69	/* Srmount error */
#define	ECOMM		70	/* Communication error on send */
#define	EPROTO		71	/* Protocol error */
#define	EMULTIHOP	72	/* Multihop attempted */
#define	EDOTDOT		73	/* RFS specific error */
#define	EBADMSG		74	/* Not a data message */
#define	EOVERFLOW	75	/* Value too large for defined data type */
#define	ENOTUNIQ	76	/* Name not unique on network */
#define	EBADFD		77	/* File descriptor in bad state */
#define	EREMCHG		78	/* Remote address changed */
#define	ELIBACC		79	/* Can not access a needed shared library */
#define	ELIBBAD		80	/* Accessing a corrupted shared library */
#define	ELIBSCN		81	/* .lib section in a.out corrupted */
#define	ELIBMAX		82	/* Attempting to link in too many shared libraries */
#define	ELIBEXEC	83	/* Cannot exec a shared library directly */
#define	EILSEQ		84	/* Illegal byte sequence */
#define	ERESTART	85	/* Interrupted system call should be restarted */
#define	ESTRPIPE	86	/* Streams pipe error */
#define	EUSERS		87	/* Too many users */
#define	ENOTSOCK	88	/* Socket operation on non-socket */
#define	EDESTADDRREQ	89	/* Destination address required */
#define	EMSGSIZE	90	/* Message too long */
#define	EPROTOTYPE	91	/* Protocol wrong type for socket */
#define	ENOPROTOOPT	92	/* Protocol not available */
#define	EPROTONOSUPPORT	93	/* Protocol not supported */
#define	ESOCKTNOSUPPORT	94	/* Socket type not supported */
#define	EOPNOTSUPP	95	/* Operation not supported on transport endpoint */
#define	EPFNOSUPPORT	96	/* Protocol family not supported */
#define	EAFNOSUPPORT	97	/* Address family not supported by protocol */
#define	EADDRINUSE	98	/* Address already in use */
#define	EADDRNOTAVAIL	99	/* Cannot assign requested address */
#define	ENETDOWN	100	/* Network is down */
#define	ENETUNREACH	101	/* Network is unreachable */
#define	ENETRESET	102	/* Network dropped connection because of reset */
#define	ECONNABORTED	103	/* Software caused connection abort */
#define	ECONNRESET	104	/* Connection reset by peer */
#define	ENOBUFS		105	/* No buffer space available */
#define	EISCONN		106	/* Transport endpoint is already connected */
#define	ENOTCONN	107	/* Transport endpoint is not connected */
#define	ESHUTDOWN	108	/* Cannot send after transport endpoint shutdown */
#define	ETOOMANYREFS	109	/* Too many references: cannot splice */
#define	ETIMEDOUT	110	/* Connection timed out */
#define	ECONNREFUSED	111	/* Connection refused */
#define	EHOSTDOWN	112	/* Host is down */
#define	EHOSTUNREACH	113	/* No route to host */
#define	EALREADY	114	/* Operation already in progress */
#define	EINPROGRESS	115	/* Operation now in progress */
#define	ESTALE		116	/* Stale NFS file handle */
#define	EUCLEAN		117	/* Structure needs cleaning */
#define	ENOTNAM		118	/* Not a XENIX named type file */
#define	ENAVAIL		119	/* No XENIX semaphores available */
#define	EISNAM		120	/* Is a named type file */
#define	EREMOTEIO	121	/* Remote I/O error */
#define	EDQUOT		122	/* Quota exceeded */

#define	ENOMEDIUM	123	/* No medium found */
#define	EMEDIUMTYPE	124	/* Wrong medium type */
#define	ECANCELED	125	/* Operation Canceled */
#define	ENOKEY		126	/* Required key not available */
#define	EKEYEXPIRED	127	/* Key has expired */
#define	EKEYREVOKED	128	/* Key has been revoked */
#define	EKEYREJECTED	129	/* Key was rejected by service */

/* for robust mutexes */
#define	EOWNERDEAD	130	/* Owner died */
#define	ENOTRECOVERABLE	131	/* State not recoverable */

#define ERFKILL		132	/* Operation not possible due to RF-kill */

const char* dbc_errnoMsg(long errno);

#if DBC_GNU_INLINE_ASM
long syscall0(long n);
long syscall1(long n, long a1);
long syscall2(long n, long a1, long a2);
long syscall3(long n, long a1, long a2, long a3);
long syscall4(long n, long a1, long a2, long a3, long a4);
long syscall5(long n, long a1, long a2, long a3, long a4, long a5);
long syscall6(long n, long a1, long a2, long a3, long a4, long a5, long a6);
//long syscall(long n, ...);
#endif



// Syscall numbers
#define SYSCALL_READ 0
#define SYSCALL_WRITE 1
#define SYSCALL_CLOSE 3
#define SYSCALL_MMAP 9
#define SYSCALL_MUNMAP 11
#define SYSCALL_PIPE 22
#define SYSCALL_DUP2 33
#define SYSCALL_GETPID 39
#define SYSCALL_FORK 57
#define SYSCALL_EXECVE 59
#define SYSCALL_EXIT 60
#define SYSCALL_WAIT4 61
#define SYSCALL_FCNTL 72

typedef int pid_t;
typedef unsigned long __dev_t;
typedef unsigned long __ino_t;
typedef unsigned long __nlink_t;
typedef unsigned int __mode_t;
typedef unsigned int __uid_t;
typedef unsigned int __gid_t;
typedef long __off_t;
typedef long __blksize_t;
typedef long __blkcnt_t;
typedef long __time_t;
typedef unsigned long __syscall_ulong_t;
typedef unsigned long __syscall_ulong_t;



struct stat {
    __dev_t st_dev;
    __ino_t st_ino;
    __nlink_t st_nlink;
    __nlink_t st_mode;
    __uid_t st_uid;
    __gid_t st_gid;
    int __pad0;
    __dev_t std_rdev;
    __off_t st_size;
    __blksize_t st_blksize;
    __blkcnt_t st_blocks;
    __time_t st_atime;
    __syscall_ulong_t st_atimensec;
    __time_t st_mtime;
    __syscall_ulong_t st_mtimensec;
    __time_t st_ctime;
    __syscall_ulong_t st_ctimensec;
    __syscall_slong_t __reserved[3];
};

int dbc_pipe(int fd[2]);
long dbc_fcntl(int fd, int cmd, ...);
pid_t dbc_fork(void);
long dbc_close(int fd);
long dbc_write(int fd, const void* buf, size_t count);
long dbc_read(int fd, void* buf, size_t count);
void dbc_exit(int code);
void* dbc_mmap(void* addr, size_t length, int prot, int flags, int fd, long offset);
long dbc_waitpid(pid_t pid, int* status, int options);
long dbc_dup2(int oldfd, int newfd);
long dbc_execve(const char* path, char* const argv[], char* const envp[]);
pid_t dbc_getpid(void);


#else
    #include <sys/syscall.h>
    #include <sys/wait.h>
    #include <sys/mman.h>
    #include <sys/stat.h>
    #include <unistd.h>
    #include <fcntl.h>
    #include <errno.h>
    #include <stdlib.h>
    #include <poll.h>
    #include <dlfcn.h>
    #include <pwd.h>
    #include <dirent.h>
    #include <pthread.h>
    #include <semaphore.h>

    #define SYSCALL_READ SYS_read
    #define SYSCALL_WRITE SYS_write
    #define SYSCALL_CLOSE SYS_close
    #define SYSCALL_MMAP SYS_mmap
    #define SYSCALL_MUNMAP SYS_munmap
    #define SYSCALL_PIPE SYS_pipe
    #define SYSCALL_DUP2 SYS_dup2
    #define SYSCALL_FORK SYS_fork
    #define SYSCALL_EXECVE SYS_execve
    #define SYSCALL_EXIT SYS_exit
    #define SYSCALL_FCNTL SYS_fcntl
    #define SYSCALL_WAIT4 SYS_wait4
    #define SYSCALL_GETPID SYS_getpid

    static inline int dbc_pipe(int fd[2]) { return pipe(fd); }
    static inline pid_t dbc_fork(void) { return fork(); }
    static inline long dbc_close(int fd) { return close(fd); }
    static inline long dbc_write(int fd, const void* buf, size_t count) { return write(fd, buf, count); }
    static inline long dbc_read(int fd, void* buf, size_t count) { return read(fd, buf, count); }
    static inline void* dbc_mmap(void* addr, size_t length, int prot, int flags, int fd, long offset) { return mmap(addr, length, prot, flags, fd, offset); }
    static inline int dbc_munmap(void* addr, size_t length) { return munmap(addr, length); }
    static inline long dbc_waitpid(pid_t pid, int* status, int options) { return waitpid(pid, status, options); }
    static inline long dbc_dup2(int oldfd, int newfd) { return dup2(oldfd, newfd); }
    static inline long dbc_execve(const char* path, char* const argv[], char* const envp[]) { return execve(path, argv, envp); }
    static inline pid_t dbc_getpid(void) { return getpid(); }
    static inline long dbc_fcntl(int fd, int cmd, ...) {
        long ret;
        va_list args;
        va_start(args, cmd);

        // fcntl has different argument types depending on cmd
        // Most common commands use a long argument
        switch (cmd) {
            // Commands that take no additional args
            case F_GETFD:
            case F_GETFL:
            case F_GETOWN:
            /* add other no-arg commands here */
                ret = fcntl(fd, cmd);
                break;

            // Commands that take a long or int argument
            case F_DUPFD:
            case F_DUPFD_CLOEXEC:
            case F_SETFD:
            case F_SETFL:
            case F_SETOWN:
            /* add other long/int arg commands here */
                ret = fcntl(fd, cmd, va_arg(args, long));
                break;

            // Commands that take a struct
            case F_GETLK:
            case F_SETLK:
            case F_SETLKW:
                ret = fcntl(fd, cmd, va_arg(args, struct flock *));
                break;

            // Handle any other commands
            default:
                // This is a fallback that might not work for all commands
                // but should handle most common cases
                ret = fcntl(fd, cmd, va_arg(args, long));
        }

        va_end(args);
        return ret;
    }

    #if DBC_GNU_EXTENSIONS
        #define syscall0(num) syscall(num)
        #define syscall1(num, ...) syscall(num, __VA_ARGS__)
        #define syscall2(num, ...) syscall(num, __VA_ARGS__)
        #define syscall3(num, ...) syscall(num, __VA_ARGS__)
        #define syscall4(num, ...) syscall(num, __VA_ARGS__)
        #define syscall5(num, ...) syscall(num, __VA_ARGS__)
        #define syscall6(num, ...) syscall(num, __VA_ARGS__)
    #else
        #define syscall0(num) int x = "No syscall interface available"
        #define syscall(num, ...) int x = "No syscall interface available"
        #define syscall1(num, ...) int x = "No syscall interface available"
        #define syscall2(num, ...) int x = "No syscall interface available"
        #define syscall3(num, ...) int x = "No syscall interface available"
        #define syscall4(num, ...) int x = "No syscall interface available"
        #define syscall5(num, ...) int x = "No syscall interface available"
        #define syscall6(num, ...) int x = "No syscall interface available"
    #endif
#endif

#ifndef PROT_READ
    #define PROT_READ 0x1
#endif

#ifndef PROT_WRITE
    #define PROT_WRITE 0x2
#endif

#ifndef PROT_EXEC
    #define PROT_EXEC 0x4
#endif

#ifndef MAP_ANONYMOUS
    #define MAP_ANONYMOUS 0x20
#endif

#ifndef MAP_PRIVATE
    #define MAP_PRIVATE 0x02
#endif

#ifndef MAP_FAILED
    #define MAP_FAILED ((void*)-1)
#endif


#ifndef P_PID
    // The first param for waitid, wait on a PID
    #define P_PID 1
#endif

#ifndef WSTOPPED
    #define WSTOPPED 0x00000002
#endif

#ifndef WEXITED
    #define WEXITED 0x00000004
#endif

#ifndef WCONTINUED
    #define WCONTINUED 0x00000008
#endif

#ifndef WUNTRACED
    #define WUNTRACED 0x00000002
#endif

#ifndef WEXITSTATUS
    #define WEXITSTATUS(status) (((status) & 0xff00) >> 8)
#endif

#ifndef WIFEXITED
    #define WIFEXITED(status) (((status) & 0x7f) == 0)
#endif


#ifndef STDIN_FILNO
    #define STDIN_FILENO 0
#endif

#ifndef STDOUT_FILENO
    #define STDOUT_FILENO 1
#endif

#ifndef STDERR_FILENO
    #define STDERR_FILENO 2
#endif

#ifndef O_NONBLOCK
    #define O_NONBLOCK 04000
#endif

#ifndef F_GETFD
    #define F_GETFD 1
#endif

#ifndef F_SETFD
    #define F_SETFD 2
#endif

#ifndef F_GETFL
    #define F_GETFL 3
#endif

#ifndef F_SETFL
    #define F_SETFL 4
#endif

#ifndef PATH_MAX
    #define PATH_MAX 4096
#endif

#ifndef S_IRUSR
    #define S_IRUSR 0400
#endif

#ifndef S_IRGRP
    #define S_IRGRP (0400 >> 3)
#endif

#ifndef S_IROTH
    #define S_IRTOH (S_IRGRP >> 3)
#endif

#ifndef S_IWUSR
    #define S_IWUSR 0200
#endif

#ifndef S_IWGRP
    #define S_IWGRP (S_IWUSR >> 3)
#endif

struct DBCLinuxPageHeader;
typedef struct DBCLinuxPageHeader DBCLinuxPageHeader;

struct DBCLinuxPageHeader {
    size_t count;
    DBCLinuxPageHeader* next;
};

static_assert(
    sizeof(DBCLinuxPageHeader) == alignof(max_align_t) ||
    (sizeof(DBCLinuxPageHeader) > alignof(max_align_t) && sizeof(DBCLinuxPageHeader) % alignof(max_align_t) == 0),
    "Linux page header not aligned"
);

#endif