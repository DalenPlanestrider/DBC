#!/bin/sh

if [ -n "$IN_DOCKER" ]; then
  # We're inside the Docker container, just build directly
  cmake -B cmake-build-musl && cmake --build cmake-build-musl
  exit $?
fi

detect_libc() {
  if ldd --version 2>&1 | grep -q "musl"; then
    echo "musl";
  elif ldd --version 2>&1 | grep -q "GNU"; then
    echo "glibc"
  else
    echo "unknown"
  fi
}

if [ "$(detect_libc)" = "musl" ]; then
  cmake -B cmake-build-musl && cmake --build cmake-build-musl
else
  if ! command -v docker &> /dev/null; then
    echo "Docker not found. Please install Docker to build on a glibc system."
    exit 1
  fi

  docker run --rm -v "$(pwd):/src" -w /src -e IN_DOCKER=1 alpine:latest \
    sh -c "apk add --no-cache build-base cmake git pkgconfig \
      libx11-dev \
      libxcb-dev \
      xcb-util-wm-dev \
      wayland-dev \
      alsa-lib-dev \
      pulseaudio-dev \
      pipewire-dev \
      freetype-dev \
      harfbuzz-dev \
      vulkan-headers \
      openssl-dev \
      glslang-dev \
      shaderc-dev && ./$(basename $0)"
fi