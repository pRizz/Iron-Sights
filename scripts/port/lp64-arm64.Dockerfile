# Native aarch64 toolchain for the 64-bit port (LP64). The 32-bit and x86_64
# builds use the root Dockerfile's image instead. Since upstream 1.1.0
# (FORK-148, UPS-004) the game is built on SDL3, which this image builds from
# the pinned source archive as the root Dockerfile does for x86_64; SDL2's
# package stays beside it until the merge lands, for main's checkouts.
FROM ubuntu:24.04

ARG HOST_UID=1000
ARG HOST_GID=1000

RUN apt-get update && \
    apt-get -y install --no-install-recommends \
        build-essential cmake ninja-build python3 git ca-certificates libsdl2-dev && \
    rm -rf /var/lib/apt/lists/*

# What SDL 3.4.18's build needs beyond libsdl2-dev's own development
# packages: its X11 check stops without the XTEST headers. A step of its own,
# so the layer above keeps its cache.
RUN apt-get update && \
    apt-get -y install --no-install-recommends wget pkg-config libxtst-dev && \
    rm -rf /var/lib/apt/lists/*

RUN if getent passwd "${HOST_UID}" >/dev/null; then \
        userdel -r "$(getent passwd "${HOST_UID}" | cut -d: -f1)" 2>/dev/null || \
        userdel "$(getent passwd "${HOST_UID}" | cut -d: -f1)"; \
    fi && \
    if getent group "${HOST_GID}" >/dev/null; then \
        groupdel "$(getent group "${HOST_GID}" | cut -d: -f1)" 2>/dev/null || true; \
    fi && \
    groupadd -g "${HOST_GID}" dev && \
    useradd -m -s /bin/bash -u "${HOST_UID}" -g "${HOST_GID}" dev
USER dev

# SDL3 from source, as upstream pins it and as the root Dockerfile builds it
# for x86_64 (the same archive, hash and switches): into
# /home/dev/sdl3-linux-aarch64, which a video tree names with
# -DSDL3_LINUX_ROOT and harness_widths.sh finds by the machine's name.
ARG SDL3_VERSION=3.4.18
ARG SDL3_SRC_SHA256=9c75cf16330322c217dedd2e0609f1124f1b54b8633e763467b4684d0f4334a3
RUN cd /home/dev && \
    wget -O sdl3-src.tar.gz "https://github.com/libsdl-org/SDL/releases/download/release-${SDL3_VERSION}/SDL3-${SDL3_VERSION}.tar.gz" && \
    echo "${SDL3_SRC_SHA256}  sdl3-src.tar.gz" | sha256sum -c -

RUN cd /home/dev && \
    mkdir -p sdl3-src && \
    tar -xzf sdl3-src.tar.gz --strip-components=1 -C sdl3-src && \
    cmake -S sdl3-src -B sdl3-build -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=/home/dev/sdl3-linux-aarch64 -DCMAKE_INSTALL_LIBDIR=lib \
        -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TESTS=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_EXAMPLES=OFF \
        -DSDL_WAYLAND=ON -DSDL_WAYLAND_SHARED=ON -DSDL_WAYLAND_LIBDECOR=ON -DSDL_WAYLAND_LIBDECOR_SHARED=ON \
        -DSDL_IBUS=OFF -DSDL_FCITX=OFF -DSDL_DBUS=ON \
        -DSDL_PULSEAUDIO=OFF -DSDL_PIPEWIRE=OFF -DSDL_JACK=OFF -DSDL_SNDIO=OFF \
        -DSDL_X11=ON -DSDL_OPENGL=ON -DSDL_VULKAN=ON -DSDL_GPU=ON -DSDL_ALSA=ON && \
    grep -q '^DBUS_FOUND:INTERNAL=1' sdl3-build/CMakeCache.txt && \
    grep -rqs '^#define SDL_VIDEO_DRIVER_X11 1' sdl3-build/include-config-*/build_config/SDL_build_config.h && \
    grep -rqs '^#define SDL_VIDEO_DRIVER_WAYLAND 1' sdl3-build/include-config-*/build_config/SDL_build_config.h && \
    grep -rqs '^#define HAVE_LIBDECOR_H 1' sdl3-build/include-config-*/build_config/SDL_build_config.h && \
    cmake --build sdl3-build -j$(nproc) && \
    cmake --install sdl3-build && \
    rm -rf sdl3-src sdl3-build

WORKDIR /home/dev/project

CMD ["/bin/bash"]
