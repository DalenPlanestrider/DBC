#!/bin/bash

case $1 in
  "freetype")
    git clone https://github.com/freetype/freetype.git
    ;;
  "harfbuzz")
    if ! command -v meson &> /dev/null; then
      echo "Error: Harfbuzz requires meson, but you don't seem to have it installed."
      exit 1
    fi

    git clone https://github.com/harfbuzz/harfbuzz.git &&
    cd harfbuzz &&
    meson setup build --default-library static &&
    ninja -C build
    ;;
  "libbacktrace")
    git clone git@github.com:ianlancetaylor/libbacktrace.git &&
    cd libbacktrace &&
    ./configure &&
    make
    ;;
  "shaderc")
    git clone https://github.com/google/shaderc.git
    git clone https://github.com/KhronosGroup/SPIRV-Tools.git shaderc/third_party/spirv-tools
    git clone https://github.com/KhronosGroup/SPIRV-Headers.git shaderc/third_party/spirv-tools/external/spirv-headers
    git clone https://github.com/KhronosGroup/glslang.git shaderc/third_party/glslang
    ;;
  "vma")
    git clone git@github.com:GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git
    ;;
  "stb_image")
    git clone https://github.com/nothings/stb.git
    ;;
  "musl")
    ABSDIR="$(pwd)/musl/installed"

    git clone git://git.musl-libc.org/musl &&
    cd musl &&
    ./configure --prefix="$ABSDIR" &&
    make install
    ;;
  "spirv-reflect")
    git clone https://github.com/KhronosGroup/SPIRV-Reflect.git
    ;;
  *)
    echo "Must supply a lib name. Supported options:"
    echo "freetype"
    echo "harfbuzz"
    echo "libbacktrace"
    echo "shaderc"
    echo "vma"
    echo "stb_image"
    echo "musl"
    echo "spirv-reflect"
    ;;
esac
