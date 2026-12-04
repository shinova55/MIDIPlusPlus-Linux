#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root=$PWD
release=$(cat VERSION)
deb_version="${release#v}"
deb_version="${deb_version/-linux./+linux.}-1"
dist="$root/dist/$release"
git diff --quiet HEAD -- || { echo "Commit source changes before packaging" >&2; exit 1; }
mkdir -p "$dist"
stage=$(mktemp -d)
trap 'rm -rf -- "$stage"' EXIT
cmake --build "${BUILD_DIR:-build}" --parallel
cmake --install "${BUILD_DIR:-build}" --prefix "$stage/pkg/usr"
mkdir "$stage/pkg/DEBIAN"
mkdir -p "$stage/debian"
printf 'Source: midiplusplus-linux\nSection: sound\n\nPackage: midiplusplus-linux\nArchitecture: amd64\n' >"$stage/debian/control"
depends=$(cd "$stage" && dpkg-shlibdeps -O -e"$stage/pkg/usr/bin/midiplusplus")
cat >"$stage/pkg/DEBIAN/control" <<EOF
Package: midiplusplus-linux
Version: $deb_version
Architecture: amd64
Maintainer: MIDI++ Linux port <linux-port@localhost>
Section: sound
Priority: optional
Depends: ${depends#shlibs:Depends=}, qt6-wayland
Description: Unofficial native Linux port of MIDI++ piano player
EOF
dpkg-deb --root-owner-group --build "$stage/pkg" "$dist/midiplusplus-linux_${deb_version}_amd64.deb"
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
source_dir="$stage/corresponding-source"
mkdir -p "$source_dir"
(cd "$source_dir" && "$root/packaging/dependency-sources.sh" "${packages[@]}")
for package in "${packages[@]}"; do
    install -Dm644 "/usr/share/doc/$package/copyright" "$app/usr/share/doc/$package/copyright"
done
mkdir -p "$app/usr/share/common-licenses" "$app/usr/share/doc/type2-runtime"
cp /usr/share/common-licenses/{GPL-2,GPL-3,LGPL-2.1,LGPL-3,Apache-2.0} "$app/usr/share/common-licenses/"
tar -xOf "$source_dir/type2-runtime-caf24f9.tar.gz" type2-runtime/LICENSE >"$app/usr/share/doc/type2-runtime/copyright"
runtime_doc="$app/usr/share/doc/type2-runtime"
cp packaging/licenses/{musl.COPYRIGHT,mimalloc.MIT} "$runtime_doc/"
tar -xOf "$source_dir/fuse-3.15.0.tar.xz" fuse-3.15.0/LICENSE >"$runtime_doc/fuse.LICENSE"
tar -xOf "$source_dir/squashfuse-0.5.2.tar.gz" squashfuse-0.5.2/LICENSE >"$runtime_doc/squashfuse.LICENSE"
cp /usr/share/doc/libzstd1/copyright "$runtime_doc/zstd.copyright"
cp /usr/share/doc/zlib1g/copyright "$runtime_doc/zlib.copyright"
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
ARCH=x86_64 ./squashfs-root/AppRun --runtime-file runtime "$app" "$dist/MIDIPlusPlus-$release-x86_64.AppImage"
cd "$root"
git archive --prefix="MIDIPlusPlus-$release/" HEAD | gzip -n >"$dist/MIDIPlusPlus-$release-source.tar.gz"
tar -cf "$dist/MIDIPlusPlus-$release-dependency-sources.tar" -C "$stage" corresponding-source
cp RELEASE-NOTES.md "$dist/"
cd "$dist"
sha256sum RELEASE-NOTES.md midiplusplus-linux_${deb_version}_amd64.deb MIDIPlusPlus-$release-x86_64.AppImage MIDIPlusPlus-$release-source.tar.gz MIDIPlusPlus-$release-dependency-sources.tar >SHA256SUMS
