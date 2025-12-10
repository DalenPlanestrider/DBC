set(DBC_OS_LINUX 1)
set(DBC_64_BIT 1)
set(DBC_ARCH_X86_64 1)
set(DBC_HAS_STDATOMIC 1)
set(DBC_POSIX 1)

include("${CMAKE_CURRENT_SOURCE_DIR}/toolchains/util/linux.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/toolchains/util/osindeptmodules.cmake")

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wno-nullability-completeness")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-nullability-completeness")
