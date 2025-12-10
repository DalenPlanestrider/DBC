set(DBC_OS_LINUX 1)
set(DBC_64_BIT 1)
set(DBC_ARCH_X86_64 1)
set(DBC_POSIX 1)
set(DBC_HAS_STDATOMIC 0)

set(DBC_LIBRARY_MUSL_PRESENT 1)
set(DBC_LIBRARY_MUSL_STATIC 1)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -static-libgcc")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -static-libstdc++ -static-libgcc")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static")
target_link_libraries(dbc PRIVATE dl)

include("${CMAKE_CURRENT_SOURCE_DIR}/toolchains/util/linux.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/toolchains/util/osindeptmodules.cmake")