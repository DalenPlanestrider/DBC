# DBC - Dalen's Base Code


# Project Status
DBC is left in an "as-is" state, for others to study, or contribute to if they desire. No further development
will be done by me at this time. Some parts are quite functional, others are stubs or significantly broken.

It taught me a lot about good and bad design principles both in native devlopment,
and in software at large, so I'll always appreciate it for that reason.




## Overview

WARNING: DBC is still in a very early pre-alpha state. APIs remain fairly unstable. Only use it as a base
for applications if you're comfortable dealing with that.

DBC is a sort of standard library for myself, combining a bunch of functionality I found myself often wanting
or rewriting across mulitple applications. Below are the specified modules, any platform specific gotchas or notes,
and implementation notes that may be of use to developers.

"Officially" the only supported compilation configuration is C23 on Clang >= 17.0.6. However, great pains
have been taken to make the code largely portable across machines, compilers, and standards, and it is likely
it will work on GCC/Clang on Linux, and on C11 or newer.

## Building



## Overarching Conventions

Some rules that parts of the code base uses to ensure consistency:

### Opts

Opts, or Optionals, are a type of struct that show up quite a bit in the code base, always named such as
`DBCOptNumber`. Any Opt must conform to these requirements:
    
1. The first field must be bool valid;
2. The second field must be ErrorCode code;
3. After that, they may contain any data they want
4. On success, an opt must be returned with valid = true, code = ERR_SUCCESS, and all fields initialized
5. On failure, an opt must be returned with valid = false and code set to the code most descriptive of the issue. The invalid opt MUST NOT require any additional cleanup operations
6. Any function that returns an Opt* MUST always return a valid Opt* in all circumstances
7. Any function that returns an Opt* MUST NEVER require cleanup of invalid Opt*'s

The simplest way to achieve 6 and 7 together is to simply return a pointer to a statically allocated
error structure on failure.


## Core
The core header of the library defines a lot of functionality used extensively throughout the system. It handles
a suite of OS/Compiler/C Standard/Other functionality detection, and sets a variety of defines that can be used
to detect the compilation environment. It also defines the system's list of error codes, which are frequently used
by any operation that can fail.

|      Define Name      |                                       Meaning                                         |
| --------------------- | ------------------------------------------------------------------------------------- |
| DBC_COMPILER_CLANG    | The compiler being used is Clang                                                      |
| DBC_COMPILER_GCC      | The compiler being used is GCC                                                        |
| DBC_COMPILER_MSVC     | The compiler being used is MSVC                                                       |
| DBC_GNU_INLINE_ASM    | The compiler being used supports GNU inline asm syntax                                |
| DBC_GNU_EXTENSIONS    | The compiler being used supports GNU C extensions (such as ##)                        |
| DBC_HAS_INCLUDE       | Either 0, or a function-like macro that checks for the presence of an include file    |
| DBC_ARCH_X86          | The target system is a 32 bit x86 machine                                             |
| DBC_ARCH_X86_64       | The target system is a 64 bit amd64 machine                                           |
| DBC_ARCH_ARM          | The target system is a 32 bit ARM machine                                             |
| DBC_ARCH_ARM64        | The target system is a 64 bit ARM/AARCH64 machine                                     |
| DBC_ARCH_MIPS         | The target system is a 32 bit MIPS machine                                            |
| DBC_ARCH_MIPS64       | The target system is a 64 bit MIPS machine                                            |
| DBC_ARCH_RISCV        | The target system is a 32 bit RISCV machine                                           |
| DBC_ARCH_RISCV64      | The target system is a 64 bit RISCV machine                                           |
| DBC_ARCH_WASM         | The target system is a WASM environment                                               |
| DBC_OS_LINUX          | The operating system is some flavor of Linux                                          |
| DBC_OS_MAC            | The operating system is desktop MacOS                                                 |
| DBC_OS_WINDOWS        | The operating system is Windows                                                       |
| DBC_OS_FREEBSD        | The operating system is FreeBSD                                                       |
| DBC_OS_POSIX          | Whatever the operating system is, it's POSIX compliant                                |
| DBC_CSTD_23           | The C standard in use is C23                                                          |
| DBC_CSTD_17           | The C standard in use is C17                                                          |
| DBC_CSTD_11           | The C standard in use is C11                                                          |
| DBC_CSTD_99           | The C standard in use is C99                                                          |
| DBC_DEBUG             | If set to 1, or undefined, enable extra debug functionality                           |
| DBC_ASSERT            | Not always a define, but exit program with msg if !cond                               |
| PACKED_STRUCT(x)      | Declare a typedef'd tightly packed struct                                             |
| nullable              | Under Clang, allow annotation that pointer may be null. Still available on others.    |

Though the nullable annotation doesn't do anything functional under other compilers, I
still like it for documentation purposes

```c
// Usage examples

PACKED_STRUCT(Name_t {
    int x;
} Name);

void myFunc(Name* nullable someParameter) {
    if (someParameter) {
        DBC_ASSERT(someParameter->x > 0, "Program exits with this msg if x <= 0");
    }
}
```

## Allocator
Everything in DBC uses an instanced allocator system. Most things that require an allocator allow passing NULL, either
via a nullable context, or just directly nullable. In such cases, the global allocator is used, which can be retrieved
and set via `dbc_globalAllocator()` and `dbc_globalAllocatorSet(DBCallocator* allocator)` respectively. The default
global allocator is merely a wrapper for the system libc's malloc. Setting the global allocator to NULL will restore
it to the default libc malloc. However, modifying the global allocator during runtime can pose significant risks, as
it is only safe to swap out if it currently has no allocations. Therefore, ideally, if one intends to swap it out,
it should be the very first thing you do in the program.

All an allocator under the hood is a vtable with some optional state. If you want to make a custom allocator, just do
something along the lines of.

```c
// 1. Create your custom type with the allocator as the FIRST field, then any state you need
struct MyAlloc_t {
    DBCAllocator base;
    int x; // or whatever state you want
}

// 2. Declare your allocation functions that will operate on the allocator
void* myalloc_alloc(void* allocator, size_t bytes) {
    struct MyAlloc_t* alloc = (struct MyAlloc_t*) allocator;

    return malloc(bytes * alloc->x); // or whatever your allocation logic is
}

// 3. Initialize the fields of the vtable, and any state, then you're good to go!
// You can now safely pass MyAlloc_t* to anything that requires a DBCAllocator*
ErrorCode myAllocInit(struct MyAlloc_t* a, int x) {
    a->base.alloc = myalloc_alloc;
    a->x = x;
    return ERR_SUCCESS;
}
```

## File
The file API is modeled after POSIX's, but it is cross platform. By default, it supports three types of operations.
Opening, reading, and writing standard text/binary files, opening dynamic libraries (.so/.DLL/etc), and reading
zip archives. Operation of the file API should be mostly opaque to the user, and familiar to anyone coming from Linux.

## Thread
Again, the thread API is largely modeled after pthread, and should be familiar to those coming from Linux. It provides
three primitives, of a thread, a mutex, and a semaphore, all in a cross platform manner. The signature for thread
functions is slightly different, however, so check thread.h for that. There are also some enhanced features, like
the ability to check what a thread's return error code is, and whether it's currently running or stopped.

## JSON
A basic JSON parser/serializer is included, for reading, manipulating, and writing JSON files and trees.

## Window
The windowing module is still in development, and allows cross-platform creation, manipulation, and querying of windows.
It has a lot of variable functionality based on platform, so use the capability query functions to determine if a feature
you need is supported on startup.

It utilizes any official system windowing libs if available, such as Win32. On platforms like Linux, where there are multiple
display servers/client libs, first, it uses conditional compilation to only enable the modules present on the devlopers system.
Then, at runtime, it will try to dynamically load the backend modules. This way one binary can be compiled that should run on
just about any Linux system. A specific backend can be chosen with an override parameter in the context, though this is generally
discouraged unless there's a particularly good reason for it.

The basic flow of using the windows is quite simple. Open one, then in a loop, handle its events. Any other operations desired (like drawing)
is outside the scope of this particular module, and should be handled by the renderer module.


