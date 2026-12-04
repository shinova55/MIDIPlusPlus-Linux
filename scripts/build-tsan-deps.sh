#!/usr/bin/env bash
# Build the matching Qt and D-Bus libraries for the full offscreen race test.
set -euo pipefail
mkdir -p "${1:?provide a scratch directory}"
cd "$1"
work=$PWD
for binary in libqt6core6t64 libdbus-1-3; do
    source_spec=$(dpkg-query -W -f='${source:Package}=${source:Version}' "$binary:$(dpkg --print-architecture)")
    mkdir -p "$binary"
    (
        cd "$binary"
        apt-get source --download-only "$source_spec"
        if [[ ! -d src ]]; then dpkg-source -x ./*.dsc src; fi
    )
done
cmake -S libdbus-1-3/src -B dbus-san -G Ninja -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS='-fsanitize=thread -fno-omit-frame-pointer' \
    -DDBUS_BUILD_TESTS=OFF
cmake --build dbus-san --target dbus-1 --parallel "${JOBS:-2}"
cmake -S libqt6core6t64/src -B qt-san -G Ninja -DCMAKE_INSTALL_PREFIX="$work/install" \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE='-O1 -DNDEBUG' -DCMAKE_C_FLAGS_RELEASE='-O1 -DNDEBUG' \
    -DQT_HOST_PATH=/usr -DQT_FORCE_FIND_TOOLS=ON -DFEATURE_sanitize_thread=ON \
    -DFEATURE_pthread_clockjoin=OFF -DFEATURE_pthread_timedjoin=OFF -DFEATURE_glib=OFF \
    -DFEATURE_opengl=OFF -DFEATURE_xcb=OFF -DFEATURE_wayland=OFF -DFEATURE_dbus=ON \
    -DFEATURE_fontconfig=OFF -DFEATURE_freetype=ON -DFEATURE_system_freetype=OFF \
    -DFEATURE_icu=OFF -DFEATURE_sql=OFF -DFEATURE_printsupport=OFF \
    -DQT_BUILD_EXAMPLES=OFF -DQT_BUILD_TESTS=OFF
cmake --build qt-san --parallel "${JOBS:-2}"
cmake --install qt-san
