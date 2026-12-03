#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root=$PWD
dist=$root/dist
mkdir -p "$dist"
stage=$(mktemp -d)
trap 'rm -rf -- "$stage"' EXIT
cmake --build build --parallel
cmake --install build --prefix "$stage/pkg/usr"
mkdir "$stage/pkg/DEBIAN"
cat >"$stage/pkg/DEBIAN/control" <<'EOF'
Package: midiplusplus-linux
Version: 1.0.6-1
Architecture: amd64
Maintainer: MIDI++ Linux port <linux-port@localhost>
Section: sound
Priority: optional
Depends: libc6 (>= 2.38), libstdc++6 (>= 14), libgcc-s1, libasound2t64, libwayland-client0, libqt6widgets6 (>= 6.10), libqt6gui6 (>= 6.10), libqt6core6t64 (>= 6.10), libqt6network6 (>= 6.10), qt6-wayland
Description: Unofficial native Linux port of MIDI++ piano player
EOF
dpkg-deb --root-owner-group --build "$stage/pkg" "$dist/midiplusplus-linux_1.0.6-1_amd64.deb"
app=$stage/AppDir
mkdir -p "$app"
cp -a "$stage/pkg/usr" "$app/"
cp packaging/midiplusplus.desktop "$app/"
cp MIDI++/logo.png "$app/midiplusplus.png"
mkdir -p "$app/usr/lib/plugins"
plugins=$(qmake6 -query QT_INSTALL_PLUGINS)
for plugin in platforms/libqwayland.so platforms/libqxcb.so platforms/libqoffscreen.so wayland-shell-integration/libxdg-shell.so wayland-decoration-client/libbradient.so wayland-graphics-integration-client/libqt-plugin-wayland-egl.so; do
    install -Dm644 "$plugins/$plugin" "$app/usr/lib/plugins/$plugin"
done
declare -a packages=(libqt6gui6 libqt6wlshellintegration6)
mapfile -t libraries < <(ldd "$app/usr/bin/midiplusplus" $(find "$app/usr/lib/plugins" -name '*.so') |
    awk '/lib(Qt6|icu|md4c|double-conversion|b2\.|proxy\.|pxbackend|pcre2-16|xcb-cursor|xcb-icccm|xcb-keysyms|xcb-image|xcb-render-util|xcb-util)/ && / => / {print $3}' | sort -u)
for lib in "${libraries[@]}"; do
    cp -L "$lib" "$app/usr/lib/"
    package=$(dpkg-query -S "$(readlink -f "$lib")" | head -1 | cut -d: -f1)
    packages+=("$package")
done
source_dir="$dist/corresponding-source"
mkdir -p "$source_dir"
(cd "$source_dir" && "$root/packaging/dependency-sources.sh" "${packages[@]}")
for package in "${packages[@]}"; do
    install -Dm644 "/usr/share/doc/$package/copyright" "$app/usr/share/doc/$package/copyright"
done
mkdir -p "$app/usr/share/common-licenses" "$app/usr/share/doc/type2-runtime"
cp /usr/share/common-licenses/{GPL-2,GPL-3,LGPL-2.1,LGPL-3,Apache-2.0} "$app/usr/share/common-licenses/"
tar -xOf "$source_dir/type2-runtime-caf24f9.tar.gz" type2-runtime/LICENSE >"$app/usr/share/doc/type2-runtime/copyright"
cat >"$app/AppRun" <<'EOF'
#!/bin/sh
set -eu
base=$(dirname "$(readlink -f "$0")")
export LD_LIBRARY_PATH="$base/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="$base/usr/lib/plugins"
exec "$base/usr/bin/midiplusplus" "$@"
EOF
chmod +x "$app/AppRun"
cd "$stage"
wget -q -O tool https://github.com/AppImage/appimagetool/releases/download/1.9.1/appimagetool-x86_64.AppImage
echo 'ed4ce84f0d9caff66f50bcca6ff6f35aae54ce8135408b3fa33abfc3cb384eb0  tool' | sha256sum -c -
chmod +x tool
head -c "$(./tool --appimage-offset)" tool >runtime
./tool --appimage-extract >/dev/null
ARCH=x86_64 ./squashfs-root/AppRun --runtime-file runtime "$app" "$dist/MIDIPlusPlus-Linux-1.0.6-x86_64.AppImage"
cd "$root"
git archive --prefix=MIDIPlusPlus-Linux/ HEAD | gzip >"$dist/MIDIPlusPlus-Linux-source.tar.gz"
cd "$dist"
sha256sum midiplusplus-linux_1.0.6-1_amd64.deb MIDIPlusPlus-Linux-1.0.6-x86_64.AppImage MIDIPlusPlus-Linux-source.tar.gz corresponding-source/* >SHA256SUMS
