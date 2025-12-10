if(EXISTS "${DBC_OPTIONAL_MODULE_DIR}/${DBC_FREETYPE_FOLDER_NAME}")
    set(DBC_LIBRARY_FREETYPE_PRESENT 1)
    set(DBC_LIBRARY_FREETYPE_STATIC 1)

    add_subdirectory("${DBC_OPTIONAL_MODULE_DIR}/${DBC_FREETYPE_FOLDER_NAME}")

    target_include_directories(dbc PRIVATE "${DBC_OPTIONAL_MODULE_DIR}/${DBC_FREETYPE_FOLDER_NAME}/include")
    target_link_libraries(dbc PRIVATE freetype)
else()
    find_package(Freetype)

    if(FREETYPE_FOUND)
        set(DBC_LIBRARY_FREETYPE_PRESENT 1)
        target_include_directories(dbc PRIVATE ${FREETYPE_INCLUDE_DIRS})
    else()
        message(WARNING "Building without Freetype support - can't render text")
    endif()
endif()

if(EXISTS "${DBC_OPTIONAL_MODULE_DIR}/${DBC_SHADERC_FOLDER_NAME}")
    set(DBC_LIBRARY_SHADERC_PRESENT 1)
    set(DBC_LIBRARY_SHADERC_STATIC 1)

    set(SHADERC_SKIP_TESTS ON)
    add_subdirectory("${DBC_OPTIONAL_MODULE_DIR}/${DBC_SHADERC_FOLDER_NAME}")

    target_include_directories(dbc PRIVATE "${DBC_OPTIONAL_MODULE_DIR}/${DBC_SHADERC_FOLDER_NAME}/libshaderc/include")
    target_link_libraries(dbc PRIVATE shaderc)
else()
    find_path(SHADERC_INCLUDE_DIR "shaderc/shaderc.h")

    if(SHADERC_INCLUDE_DIR)
        set(DBC_LIBRARY_SHADERC_PRESENT 1)
        target_include_directories(dbc PRIVATE ${SHADERC_INCLUDE_DIR})
    endif()
endif()

if(EXISTS "${DBC_OPTIONAL_MODULE_DIR}/${DBC_GLSLANG_FOLDER_NAME}")
    #TODO: handle using glslang
else()
    find_path(GLSLANG_INCLUDE_DIR "glslang/Include/glslang_c_interface.h")

    if(GLSLANG_INCLUDE_DIR)
        set(DBC_LIBRARY_GLSLANG_PRESENT 1)
        target_include_directories(dbc PRIVATE ${GLSLSANG_INCLUDE_DIR})
    endif()
endif()


if(EXISTS "${DBC_OPTIONAL_MODULE_DIR}/${DBC_STB_FOLDER_NAME}")
    set(DBC_LIBRARY_STB_PRESENT 1)
    set(DBC_LIBRARY_STB_STATIC 1)

    target_include_directories(dbc PRIVATE "${DBC_OPTIONAL_MODULE_DIR}/${DBC_STB_FOLDER_NAME}")
    target_sources(dbc PRIVATE "${DBC_OPTIONAL_MODULE_DIR}/stbimageimpl.c")
endif()

if(EXISTS "${DBC_OPTIONAL_MODULE_DIR}/${DBC_VMA_FOLDER_NAME}")
    add_subdirectory("${DBC_OPTIONAL_MODULE_DIR}/${DBC_VMA_FOLDER_NAME}")

    target_include_directories(dbc PRIVATE "${DBC_OPTIONAL_MODULE_DIR}/${DBC_VMA_FOLDER_NAME}/include")
    target_link_libraries(dbc PRIVATE VulkanMemoryAllocator)
    target_sources(dbc PRIVATE "${DBC_OPTIONAL_MODULE_DIR}/vmaimpl.cpp")

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        set(NO_EXCEPTION_FLAGS "-fno-exceptions -fno-rtti -fno-use-cxa-atexit -fno-threadsafe-statics")
    endif()

    # Add compile options just for vmaimpl.cpp
    set_source_files_properties(
        "${DBC_OPTIONAL_MODULE_DIR}/vmaimpl.cpp"
        PROPERTIES
        COMPILE_FLAGS "${NO_EXCEPTION_FLAGS}"
        LINK_FLAGS "-static-libstdc++"
    )

    set(DBC_LIBRARY_VMA_PRESENT 1)
    set(DBC_LIBRARY_VMA_STATIC 1)
endif()

if(EXISTS "${DBC_OPTIONAL_MODULE_DIR}/${DBC_LIB_BACKTRACE_NAME}")
    if(NOT EXISTS "${DBC_OPTIONAL_MODULE_DIR}/${DBC_LIB_BACKTRACE_NAME}/.libs")
        message(FATAL_ERROR "libbacktrace needs to be built first, with ./configure && make in its dir")
    endif()

    add_library(libbacktrace STATIC IMPORTED)
    set_target_properties(libbacktrace PROPERTIES
        IMPORTED_LOCATION "${DBC_OPTIONAL_MODULE_DIR}/${DBC_LIB_BACKTRACE_NAME}/.libs/libbacktrace.a"
        INTERFACE_INCLUDE_DIRS "${DBC_OPTIONAL_MODULE_DIR}/${DBC_LIB_BACKTRACE_NAME}"
    )

    target_link_libraries(dbc PRIVATE libbacktrace)
    target_include_directories(dbc PRIVATE "${DBC_OPTIONAL_MODULE_DIR}/${DBC_LIB_BACKTRACE_NAME}")

    set(DBC_LIBRARY_BACKTRACE_PRESENT 1)
    set(DBC_LIBRARY_BACKTRACE_STATIC 1)
endif()


if(EXISTS "${DBC_OPTIONAL_MODULE_DIR}/${DBC_HARFBUZZ_FOLDER_NAME}")
    if (DBC_HARFBUZZ_CMAKE) # CLI option
        add_subdirectory("${DBC_OPTIONAL_MODULE_DIR}/${DBC_HARFBUZZ_FOLDER_NAME}")
        target_include_directories(dbc PRIVATE "${DBC_OPTIONAL_MODULE_DIR}/${DBC_HARFBUZZ_FOLDER_NAME}/src")
        target_link_libraries(dbc PRIVATE "harfbuzz")

        set(DBC_LIBRARY_HARFBUZZ_PRESENT 1)
        set(DBC_LIBRARY_HARFBUZZ_STATIC 1)
    else()
        add_library(harfbuzz STATIC IMPORTED)
        set_target_properties(harfbuzz PROPERTIES
            IMPORTED_LOCATION "${DBC_OPTIONAL_MODULE_DIR}/${DBC_HARFBUZZ_FOLDER_NAME}/build/src/libharfbuzz.a"
            INTERFACE_INCLUDE_DIRS "${DBC_OPTIONAL_MODULE_DIR}/${DBC_HARFBUZZ_FOLDER_NAME}/src"
        )

        target_link_libraries(dbc PRIVATE harfbuzz)

        set(DBC_LIBRARY_HARFBUZZ_PRESENT 1)
        set(DBC_LIBRARY_HARFBUZZ_STATIC 1)
    endif()
else()
    find_path(HARFBUZZ_INCLUDE_DIR "harfbuzz/hb.h")
    if(HARFBUZZ_INCLUDE_DIR)
        set(DBC_LIBRARY_HARFBUZZ_PRESENT 1)
        target_include_directories(dbc PRIVATE ${HARFBUZZ_INCLUDE_DIR})
    elseif(DBC_LIBRARY_FREETYPE_PRESENT)
        message(WARNING "Compiling with Freetype support, but not Harfbuzz - unicode likely to not work")
    endif()
endif()

if(EXISTS "${DBC_OPTIONAL_MODULE_DIR}/${DBC_SPIRV_REFLECT_FOLDER_NAME}")
    target_include_directories(dbc PRIVATE "${DBC_OPTIONAL_MODULE_DIR}/${DBC_SPIRV_REFLECT_FOLDER_NAME}")
    target_sources(dbc PRIVATE "${DBC_OPTIONAL_MODULE_DIR}/${DBC_SPIRV_REFLECT_FOLDER_NAME}/spirv_reflect.c")
    set(DBC_LIBRARY_SPIRV_REFLECT_PRESENT 1)
    set(DBC_LIBRARY_SPIRV_REFLECT_STATIC 1)
endif()


# Musl now considered a build target, handled by the toolchain file instead of the modules utility
#if(EXISTS "${DBC_OPTIONAL_MODULE_DIR}/${DBC_MUSL_FOLDER_NAME}")
#    set(MUSL_INC "${DBC_OPTIONAL_MODULE_DIR}/${DBC_MUSL_FOLDER_NAME}/installed/include")
#    set(MUSL_LIB "${DBC_OPTIONAL_MODULE_DIR}/${DBC_MUSL_FOLDER_NAME}/installed/lib")
#
#    if(CMAKE_C_COMPILER_ID STREQUAL "Clang")
#        execute_process(
#            COMMAND ${CMAKE_C_COMPILER} -print-resource-dir
#            OUTPUT_VARIABLE CLANG_RESOURCE_DIR
#            OUTPUT_STRIP_TRAILING_WHITESPACE
#        )
#
#        set(CLANG_INCLUDE_DIR "${CLANG_RESOURCE_DIR}/include")
#
#
#        set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -nostdinc -isystem ${MUSL_INC}")
#        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -nostdinc -isystem ${MUSL_INC}")
#        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -nostdlib -L${MUSL_LIB} ${MUSL_LIB}/crt1.o ${MUSL_LIB}/crti.o -lc ${MUSL_LIB}/crtn.o")
#
#    endif()
#
#    set(DBC_LIBRARY_MUSL_PRESENT 1)
#    set(DBC_LIBRARY_MUSL_STATIC 1)
#endif()