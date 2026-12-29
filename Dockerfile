FROM ubuntu:24.04

ARG SDL2_VERSION=2.30.11
ARG SDL2_SRC_SHA1=f3cdd91df44653518d4f3db5fdc775170016aa85
ARG SDL2_MINGW_SHA1=a44b17a6521b40e04d7beaae90b4b3ce19e62e7b

ARG HOST_UID=1000
ARG HOST_GID=1000

RUN echo ">> install distro packages ..." &&  \
    apt update && \
    apt -y install bash-completion sudo wget make git python3 build-essential

RUN echo ">> install PC port (Linux i686) build dependencies ..." &&  \
    dpkg --add-architecture i386 && \
    apt update && \
    apt -y install cmake gcc-multilib g++-multilib \
        libx11-dev:i386 libxext-dev:i386 libxrandr-dev:i386 libxcursor-dev:i386 \
        libxfixes-dev:i386 libxi-dev:i386 libxss-dev:i386 libasound2-dev:i386 \
        libudev-dev:i386 libgl-dev:i386

RUN echo ">> install PC port (Windows x86) cross-build dependencies ..." &&  \
    apt -y install gcc-mingw-w64-i686 g++-mingw-w64-i686 binutils-mingw-w64-i686

# apt update: this layer and the ones after it rebuild while the earlier layers'
# package lists stay cached, and a stale list names archives the mirror dropped.
RUN echo ">> install PC port (Windows x64) cross-build dependencies (WIN64-001) ..." &&  \
    apt update && \
    apt -y install gcc-mingw-w64-x86-64 g++-mingw-w64-x86-64 binutils-mingw-w64-x86-64

RUN echo ">> install 64-bit SDL2 (native architecture, for the LP64 diagnostics) ..." &&  \
    apt -y install --no-install-recommends libsdl2-dev

RUN echo ">> setup workspace ..." &&  \
    echo '%sudo ALL=(ALL) NOPASSWD:ALL' >> /etc/sudoers && \
    if getent passwd "${HOST_UID}" >/dev/null; then \
        userdel -r "$(getent passwd "${HOST_UID}" | cut -d: -f1)" 2>/dev/null || \
        userdel "$(getent passwd "${HOST_UID}" | cut -d: -f1)"; \
    fi && \
    if getent group "${HOST_GID}" >/dev/null; then \
        groupdel "$(getent group "${HOST_GID}" | cut -d: -f1)" 2>/dev/null || true; \
    fi && \
    groupadd -g "${HOST_GID}" dev && \
    useradd -m -s /bin/bash -u "${HOST_UID}" -g "${HOST_GID}" dev && \
    usermod -aG sudo dev
USER dev

RUN echo ">> build SDL2 (i686) from source ..." && \
    cd /home/dev && \
    wget -O sdl2-src.tar.gz "https://github.com/libsdl-org/SDL/releases/download/release-${SDL2_VERSION}/SDL2-${SDL2_VERSION}.tar.gz" && \
    echo "${SDL2_SRC_SHA1}  sdl2-src.tar.gz" | sha1sum -c - && \
    mkdir -p sdl2-src && \
    tar -xzf sdl2-src.tar.gz --strip-components=1 -C sdl2-src && \
    cmake -S sdl2-src -B sdl2-build -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_C_FLAGS=-m32 -DCMAKE_CXX_FLAGS=-m32 \
        -DCMAKE_SHARED_LINKER_FLAGS=-m32 -DCMAKE_EXE_LINKER_FLAGS=-m32 \
        -DCMAKE_INSTALL_PREFIX=/home/dev/sdl2-linux-i686 -DCMAKE_INSTALL_LIBDIR=lib/i386-linux-gnu \
        -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TESTS=OFF \
        -DSDL_WAYLAND=OFF -DSDL_IBUS=OFF -DSDL_FCITX=OFF -DSDL_DBUS=OFF \
        -DSDL_PULSEAUDIO=OFF -DSDL_JACK=OFF -DSDL_SNDIO=OFF -DSDL_LIBSAMPLERATE=OFF \
        -DSDL_X11=ON -DSDL_OPENGL=ON -DSDL_ALSA=ON && \
    cmake --build sdl2-build -j$(nproc) && \
    cmake --install sdl2-build && \
    rm -rf sdl2-src sdl2-build sdl2-src.tar.gz

RUN echo ">> get SDL2 (Windows x86, MinGW development package) ..." && \
    cd /home/dev && \
    wget -O sdl2-mingw.tar.gz "https://github.com/libsdl-org/SDL/releases/download/release-${SDL2_VERSION}/SDL2-devel-${SDL2_VERSION}-mingw.tar.gz" && \
    echo "${SDL2_MINGW_SHA1}  sdl2-mingw.tar.gz" | sha1sum -c - && \
    mkdir -p sdl2-mingw && \
    tar -xzf sdl2-mingw.tar.gz -C sdl2-mingw && \
    rm sdl2-mingw.tar.gz

# SDL3, since upstream 1.1.0 (FORK-148, UPS-003). Everything above is the image
# `main` builds, kept line for line so that Docker reuses its layers and `main`'s
# checkouts can build in this image too; SDL2 stays until the last build that
# uses it has moved (UPS-004). These arguments are declared here, not at the
# top, so that the layers above keep their cache. Upstream's own Dockerfile
# builds SDL3 for x86_64 only: the 32-bit build is the fork's, for the 32-bit
# Linux game and the video reference of the 64-bit port.
ARG SDL3_VERSION=3.4.18
ARG SDL3_SRC_SHA1=847b04b4db4c1f8e4c8f55df90728a62f701adeb
ARG SDL3_SRC_SHA256=9c75cf16330322c217dedd2e0609f1124f1b54b8633e763467b4684d0f4334a3
ARG SDL3_MINGW_SHA1=b3ff857db027b77c2e046902a136fa2c42da5283

# One download for both widths; the archive stays in the image (16 MB).
RUN echo ">> get SDL3's source ..." && \
    cd /home/dev && \
    wget -O sdl3-src.tar.gz "https://github.com/libsdl-org/SDL/releases/download/release-${SDL3_VERSION}/SDL3-${SDL3_VERSION}.tar.gz" && \
    echo "${SDL3_SRC_SHA1}  sdl3-src.tar.gz" | sha1sum -c - && \
    echo "${SDL3_SRC_SHA256}  sdl3-src.tar.gz" | sha256sum -c -

# SDL 3.4.18's X11 check stops without the XTEST headers, which nothing above
# installs (upstream's own package list lacks them too). A step of its own,
# so the layers above keep their cache.
USER root
RUN apt-get update && \
    apt-get -y install --no-install-recommends libxtst-dev libxtst-dev:i386 && \
    rm -rf /var/lib/apt/lists/*
USER dev

# Upstream's recipe (its Dockerfile and CI): SDL_DBUS=ON for rtkit thread
# priority, Wayland and libdecor on (dlopen'd, so the library still needs only
# libc and libm). The development packages come with libsdl2-dev above.
RUN echo ">> build SDL3 (x86_64) from source ..." && \
    cd /home/dev && \
    mkdir -p sdl3-src && \
    tar -xzf sdl3-src.tar.gz --strip-components=1 -C sdl3-src && \
    cmake -S sdl3-src -B sdl3-build -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=/home/dev/sdl3-linux-x86_64 -DCMAKE_INSTALL_LIBDIR=lib \
        -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TESTS=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_EXAMPLES=OFF \
        -DSDL_WAYLAND=ON -DSDL_WAYLAND_SHARED=ON -DSDL_WAYLAND_LIBDECOR=ON -DSDL_WAYLAND_LIBDECOR_SHARED=ON \
        -DSDL_IBUS=OFF -DSDL_FCITX=OFF -DSDL_DBUS=ON \
        -DSDL_PULSEAUDIO=OFF -DSDL_PIPEWIRE=OFF -DSDL_JACK=OFF -DSDL_SNDIO=OFF \
        -DSDL_X11=ON -DSDL_OPENGL=ON -DSDL_VULKAN=ON -DSDL_GPU=ON -DSDL_ALSA=ON && \
    grep -q '^DBUS_FOUND:INTERNAL=1' sdl3-build/CMakeCache.txt && \
    grep -rqs '^#define SDL_VIDEO_DRIVER_WAYLAND 1' sdl3-build/include-config-*/build_config/SDL_build_config.h && \
    grep -rqs '^#define HAVE_LIBDECOR_H 1' sdl3-build/include-config-*/build_config/SDL_build_config.h && \
    cmake --build sdl3-build -j$(nproc) && \
    cmake --install sdl3-build && \
    rm -rf sdl3-src sdl3-build

# The i386 libraries above (X11, ALSA, udev, GL) are what the 32-bit SDL2 was
# built on; the same switches, with SDL3's GPU, Vulkan and camera parts off.
RUN echo ">> build SDL3 (i686) from source ..." && \
    cd /home/dev && \
    mkdir -p sdl3-src && \
    tar -xzf sdl3-src.tar.gz --strip-components=1 -C sdl3-src && \
    cmake -S sdl3-src -B sdl3-build -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_C_FLAGS=-m32 -DCMAKE_CXX_FLAGS=-m32 -DCMAKE_ASM_FLAGS=-m32 \
        -DCMAKE_SHARED_LINKER_FLAGS=-m32 -DCMAKE_EXE_LINKER_FLAGS=-m32 \
        -DCMAKE_INSTALL_PREFIX=/home/dev/sdl3-linux-i686 -DCMAKE_INSTALL_LIBDIR=lib \
        -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TESTS=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_EXAMPLES=OFF \
        -DSDL_WAYLAND=OFF -DSDL_IBUS=OFF -DSDL_FCITX=OFF -DSDL_DBUS=OFF \
        -DSDL_PULSEAUDIO=OFF -DSDL_PIPEWIRE=OFF -DSDL_JACK=OFF -DSDL_SNDIO=OFF \
        -DSDL_VULKAN=OFF -DSDL_GPU=OFF -DSDL_CAMERA=OFF \
        -DSDL_X11=ON -DSDL_OPENGL=ON -DSDL_ALSA=ON && \
    grep -rqs '^#define SDL_VIDEO_DRIVER_X11 1' sdl3-build/include-config-*/build_config/SDL_build_config.h && \
    cmake --build sdl3-build -j$(nproc) && \
    cmake --install sdl3-build && \
    rm -rf sdl3-src sdl3-build

# one package, both targets: x86_64-w64-mingw32/ and i686-w64-mingw32/
RUN echo ">> get SDL3 (Windows, MinGW development package) ..." && \
    cd /home/dev && \
    wget -O sdl3-mingw.tar.gz "https://github.com/libsdl-org/SDL/releases/download/release-${SDL3_VERSION}/SDL3-devel-${SDL3_VERSION}-mingw.tar.gz" && \
    echo "${SDL3_MINGW_SHA1}  sdl3-mingw.tar.gz" | sha1sum -c - && \
    mkdir -p sdl3-mingw && \
    tar -xzf sdl3-mingw.tar.gz -C sdl3-mingw && \
    rm sdl3-mingw.tar.gz

WORKDIR /home/dev/project

CMD ["/bin/bash"]
