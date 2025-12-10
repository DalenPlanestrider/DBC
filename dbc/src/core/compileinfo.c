#include "dbc/core/compileinfo.h"

static const DBCModuleCompilationInfo infos[] = {
    {
        .libname = dbc_static_sv("shaderc"),
        .supported = DBC_LIBRARY_SHADERC_PRESENT,
        .staticallyLinked = DBC_LIBRARY_SHADERC_STATIC
    },
    {
        .libname = dbc_static_sv("glslang"),
        .supported = DBC_LIBRARY_GLSLANG_PRESENT,
        .staticallyLinked = DBC_LIBRARY_GLSLANG_STATIC
    },
    {
        .libname = dbc_static_sv("FreeType"),
        .supported = DBC_LIBRARY_FREETYPE_PRESENT,
        .staticallyLinked = DBC_LIBRARY_FREETYPE_STATIC
    },
    {
        .libname = dbc_static_sv("HarfBuzz"),
        .supported = DBC_LIBRARY_HARFBUZZ_PRESENT,
        .staticallyLinked = DBC_LIBRARY_HARFBUZZ_STATIC,
    },
    {
        .libname = dbc_static_sv("VulkanMemoryAllocator"),
        .supported = DBC_LIBRARY_VMA_PRESENT,
        .staticallyLinked = DBC_LIBRARY_VMA_STATIC
    },
    {
        .libname = dbc_static_sv("libbacktrace"),
        .supported = DBC_LIBRARY_BACKTRACE_PRESENT,
        .staticallyLinked = DBC_LIBRARY_BACKTRACE_STATIC
    },
    {
        .libname = dbc_static_sv("ALSA"),
        .supported = DBC_LIBRARY_ALSA_PRESENT,
        .staticallyLinked = DBC_LIBRARY_ALSA_STATIC
    },
    {
        .libname = dbc_static_sv("PulseAudio"),
        .supported = DBC_LIBRARY_PULSE_PRESENT,
        .staticallyLinked = DBC_LIBRARY_PULSE_STATIC,
    },
    {
        .libname = dbc_static_sv("PipeWire"),
        .supported = DBC_LIBRARY_PIPEWIRE_PRESENT,
        .staticallyLinked = DBC_LIBRARY_PIPEWIRE_STATIC,
    },
    {
        .libname = dbc_static_sv("xlib"),
        .supported = DBC_LIBRARY_XLIB_PRESENT,
        .staticallyLinked = DBC_LIBRARY_XLIB_STATIC
    },
    {
        .libname = dbc_static_sv("XCB"),
        .supported = DBC_LIBRARY_XCB_PRESENT,
        .staticallyLinked = DBC_LIBRARY_XCB_STATIC
    },
    {
        .libname = dbc_static_sv("Wayland"),
        .supported = DBC_LIBRARY_WAYLAND_PRESENT,
        .staticallyLinked = DBC_LIBRARY_WAYLAND_STATIC
    },
    {
        .libname = dbc_static_sv("OpenSSL"),
        .supported = DBC_LIBRARY_OPENSSL_PRESENT,
        .staticallyLinked = DBC_LIBRARY_OPENSSL_STATIC
    },
};

DBCCompInfoModules modules = {
    .type = DBC_COMPILEINFO_DBC_MODULE_LIST,
    .next = NULL,
    .count = arraylen(infos),
    .modules = infos
};

DBCCompInfoVersion version = {
    .type = DBC_COMPILEINFO_DBC_VERSION,
    .next = &modules,
    .version = DBC_VERSION
};

const DBCCompileInfo* dbc_getCompileInfo(void) {
    return (DBCCompileInfo*)&version;
}