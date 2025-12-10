include("${CMAKE_CURRENT_SOURCE_DIR}/toolchains/util/functions.cmake")

# OS source
file(GLOB DBC_LINUX_CORE_SRC "${CMAKE_CURRENT_SOURCE_DIR}/dbc/src/platform/linux/core/*.c")
file(GLOB DBC_LINUX_EXPERIMENTAL_SRC "${CMAKE_CURRENT_SOURCE_DIR}/dbc/src/platform/linux/experimental/*.c")
file(GLOB DBC_LINUX_FORMAT_SRC "${CMAKE_CURRENT_SOURCE_DIR}/dbc/src/platform/linux/format/*.c")
file(GLOB DBC_LINUX_GUI_SRC "${CMAKE_CURRENT_SOURCE_DIR}/dbc/src/platform/linux/gui/*.c")
file(GLOB DBC_LINUX_MATH_SRC "${CMAKE_CURRENT_SOURCE_DIR}/dbc/src/platform/linux/math/*.c")
file(GLOB DBC_LINUX_RENDER_SRC "${CMAKE_CURRENT_SOURCE_DIR}/dbc/src/platform/linux/render/*.c")
file(GLOB DBC_LINUX_SYSTEM_SRC "${CMAKE_CURRENT_SOURCE_DIR}/dbc/src/platform/linux/system/*.c")
file(GLOB DBC_LINUX_UTIL_SRC "${CMAKE_CURRENT_SOURCE_DIR}/dbc/src/platform/linux/util/*.c")
file(GLOB DBC_LINUX_WINDOW_SRC "${CMAKE_CURRENT_SOURCE_DIR}/dbc/src/platform/linux/window/*.c")
file(GLOB DBC_LINUX_LIB_SRC "${CMAKE_CURRENT_SOURCE_DIR}/dbc/src/platform/linux/lib/*.c")

target_sources(dbc PRIVATE
    ${DBC_LINUX_CORE_SRC}
    ${DBC_LINUX_EXPERIMENTAL_SRC}
    ${DBC_LINUX_FORMAT_SRC}
    ${DBC_LINUX_GUI_SRC}
    ${DBC_LINUX_MATH_SRC}
    ${DBC_LINUX_RENDER_SRC}
    ${DBC_LINUX_SYSTEM_SRC}
    ${DBC_LINUX_UTIL_SRC}
    ${DBC_LINUX_WINDOW_SRC}
    ${DBC_LINUX_LIB_SRC}
)

# System library detection
find_path(X11_INCLUDE_DIR X11/Xlib.h)
if(X11_INCLUDE_DIR)
    set(DBC_LIBRARY_XLIB_PRESENT 1)
    target_include_directories(dbc PRIVATE ${X11_INCLUDE_DIR})
endif()

find_path(XCB_INCLUDE_DIR xcb/xcb.h)
if(XCB_INCLUDE_DIR)
    set(DBC_LIBRARY_XCB_PRESENT 1)
    target_include_directories(dbc PRIVATE ${XCB_INCLUDE_DIR})
endif()

find_path(XCB_EWMH_INCLUDE_DIR xcb/xcb_ewmh.h)
if(XCB_EWMH_INCLUDE_DIR)
    set(DBC_LIBRARY_XCB_EWMH_PRESENT 1)
    target_include_directories(dbc PRIVATE ${XCB_EWMH_INCLUDE_DIR})
endif()


find_path(WAYLAND_INCLUDE_DIR wayland-client.h)
if(WAYLAND_INCLUDE_DIR)
    set(DBC_LIBRARY_WAYLAND_PRESENT 1)
    target_include_directories(dbc PRIVATE ${WAYLAND_INCLUDE_DIR})
endif()

find_path(WAYLANDEGL_INCLUDE_DIR wayland-egl.h)
if(WAYLANDEGL_INCLUDE_DIR)
    set(DBC_LIBRARY_WAYLANDEGL_PRESENT 1)
    target_include_directories(dbc PRIVATE ${WAYLANDEGL_INCLUDE_DIR})
endif()


find_path(VULKAN_INCLUDE_DIR vulkan/vulkan.h)
if(VULKAN_INCLUDE_DIR)
    set(DBC_LIBRARY_VULKAN_PRESENT 1)
endif()

find_path(GL_INCLUDE_DIR GL/gl.h)
if(GL_INCLUDE_DIR)
    set(DBC_LIBRARY_GL_PRESENT 1)
endif()

find_path(GLES_INCLUDE_DIR GLES3/gl3.h)
if(GLES_INCLUDE_DIR)
    set(DBC_LIBRARY_GLES_PRESENT 1)
endif()

find_path(EGL_INCLUDE_DIR EGL/egl.h)
if(EGL_INCLUDE_DIR)
    set(DBC_LIBRARY_EGL_PRESENT 1)
endif()

find_path(OPENSSL_INCLUDE_DIR openssl/ssl.h)
if(OPENSSL_INCLUDE_DIR)
    set(DBC_LIBRARY_OPENSSL_PRESENT 1)
    target_include_directories(dbc PRIVATE ${OPENSSL_INCLUDE_DIR})
endif()

find_path(ALSA_INCLUDE_DIR alsa/asoundlib.h)
if(ALSA_INCLUDE_DIR)
    set(DBC_LIBRARY_ALSA_PRESENT 1)
    target_include_directories(dbc PRIVATE ${ALSA_INCLUDE_DIR})
endif()

find_path(PULSE_INCLUDE_DIR pulse/pulseaudio.h)
if(PULSE_INCLUDE_DIR)
    set(DBC_LIBRARY_PULSE_PRESENT 1)
    target_include_directories(dbc PRIVATE ${PULSE_INCLUDE_DIR})
endif()

function(check_library_dir base_dir library_name result_var include_dir_var)
    file(GLOB library_dirs "${base_dir}/${library_name}*")
    if(library_dirs)
        set(${result_var} TRUE PARENT_SCOPE)
        set(${include_dir_var} ${library_dirs} PARENT_SCOPE)
    else()
        set(${result_var} FALSE PARENT_SCOPE)
    endif()
endfunction()

check_library_dir("/usr/include" "pipewire-" PIPEWIRE_FOUND PIPEWIRE_DIR)
if(NOT PIPEWIRE_FOUND)
    check_library_dir("/usr/local/include" "pipewire-" PIPEWIRE_FOUND PIPEWIRE_DIR)
endif()

check_library_dir("/usr/include" "spa-" SPA_FOUND SPA_DIR)
if(NOT SPA_FOUND)
    check_library_dir("/usr/local/include" "spa-" SPA_FOUND SPA_DIR)
endif()

if(PIPEWIRE_FOUND AND SPA_FOUND)
    set(DBC_LIBRARY_PIPEWIRE_PRESENT 1)
    target_include_directories(dbc PRIVATE ${PIPEWIRE_DIR} ${SPA_DIR})
endif()