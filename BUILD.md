# Build and install from source

## Tested on Pop!_OS 26.04 x86-64

The target host provided GCC 15.2, Qt 6.10.2 (minimum 6.8 for desktop color-scheme selection), ALSA 1.2.15.3 and Wayland 1.26. The commands below use package names from its resolute repositories.

```sh
sudo apt install build-essential cmake ninja-build pkg-config qt6-base-dev qt6-wayland libasound2-dev libwayland-dev python3
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
build/midiplusplus
```

For Clang select CC=clang and CXX=clang++ before configuring a fresh build directory. Windows continues to use MIDI++.sln. Set BUILD_DIR to select a separate configured Release tree. For release artifacts run `packaging/package.sh` from a committed source tree with git, wget, dpkg-deb, qmake6 and sha256sum available. Packaging downloads a SHA-256 pinned appimagetool. Playback runs offline. The Linux executable, generated protocols and all application code are built from source. Archive the matching source with every distribution.

## Other distribution toolchains

Use CMake 3.20 or newer, a C compiler, a C++20 compiler, Qt 6.8 or newer (including Widgets, Concurrent, Network, D-Bus and Test), ALSA, Linux input headers and Wayland client headers with wayland-scanner. Python 3 runs fixture and GUI tests. On Wayland, install the Qt Wayland platform plugin for the installed Qt release. The COSMIC protocol definitions ship with MIDI++. The application has no RtMidi dependency.

These are candidate dependency commands for user-managed development hosts. The Pop!/Ubuntu package set above was exercised on Pop!_OS 26.04. The following distribution commands have not been tested by this project. Check repository versions before installing, especially Qt on older suites.

| Distribution | Development packages |
|---|---|
| Ubuntu / Debian | `sudo apt install build-essential cmake ninja-build pkg-config qt6-base-dev qt6-wayland libasound2-dev libwayland-dev python3` |
| Fedora | `sudo dnf install gcc gcc-c++ cmake ninja-build pkgconf-pkg-config qt6-qtbase-devel alsa-lib-devel wayland-devel kernel-headers python3` |
| Arch | `sudo pacman -S --needed base-devel cmake ninja pkgconf qt6-base alsa-lib wayland linux-api-headers python` |
| openSUSE | `sudo zypper install gcc gcc-c++ cmake ninja pkgconf qt6-base-devel alsa-devel wayland-devel linux-glibc-devel python3` |

Confirm the Qt version using `pkg-config --modversion Qt6Widgets`. Configure, compile and run CTest with the commands above. A skipped ALSA test means the kernel sequencer was unavailable.

### Optional per-user installation

Use a dedicated prefix so removal affects only this installation. These commands assume the prefix is new or already dedicated to MIDI++.

```sh
prefix="$HOME/.local/opt/midiplusplus"
cmake --install build --prefix "$prefix"
"$prefix/bin/midiplusplus"
```

To update, quit the application and install a verified new build into the same dedicated prefix. To uninstall, remove that specific prefix after checking its contents. Personal configuration and music live outside it. The DEB also installs a menu launcher using the system executable path.

## Device access

Check `test -w /dev/uinput && echo ready`. This host already granted access to the logged-in desktop user. If the device is missing, an administrator can load it with `sudo modprobe uinput`. Systems using systemd-logind can grant a seat-specific ACL by installing this single rule in /etc/udev/rules.d/70-midiplusplus-uinput.rules.

```udev
SUBSYSTEM=="misc", KERNEL=="uinput", TAG+="uaccess"
```

After confirming that this rule suits the host, an administrator can install it with the following commands. If a file by this name already exists, inspect it first.

```sh
printf '%s\n' 'SUBSYSTEM=="misc", KERNEL=="uinput", TAG+="uaccess"' | sudo tee /etc/udev/rules.d/70-midiplusplus-uinput.rules >/dev/null
sudo udevadm control --reload-rules
sudo udevadm trigger --action=change --subsystem-match=misc --sysname-match=uinput
test -w /dev/uinput && echo ready
```

Check from the active local graphical session. Logging out and back in is normally unnecessary after the ACL has been applied. If the active seat ACL has not refreshed, log out and back in and test again. To remove a rule installed solely for this application, remove `/etc/udev/rules.d/70-midiplusplus-uinput.rules`, reload and trigger using the two udevadm commands above, and verify the effective permissions after a fresh session or reboot. Other host rules can independently grant access.

Access allows other programs under the same user to create virtual input devices. It grants no physical keyboard read permission. The packages leave device policy to the administrator. Launch MIDI++ under your regular desktop account.

Packaging also requires Debian source indexes (deb-src) for the distribution packages used in the AppImage. The packaging script retrieves matching sources for bundled Qt and other shared libraries and stores them in the versioned dependency-sources.tar archive, together with the AppImage runtime source and its FUSE build inputs. Keep this archive, the application source archive and SHA256SUMS with the packages. The AppImage expects a compatible x86-64 glibc, graphics stack, Wayland/X11 client runtime and ALSA userspace on the host.


## Source distribution

Extract the application source archive and run the CMake instructions above to build the release executable. The matching dependency archive contains Ubuntu source control files, upstream tarballs and Debian packaging patches. Use `dpkg-source -x PACKAGE.dsc` alongside its tarballs. The runtime archive includes its build scripts and patches. AppImage libraries load dynamically from usr/lib. To use a compatible modified library, extract the AppImage, replace the library in squashfs-root/usr/lib, and run squashfs-root/AppRun. The Debian build uses system libraries. Qt's open-source notices, protocol licenses and the application's GPL-3.0 text accompany the payloads.

To recreate the distributable source archives, run packaging/package.sh in a committed Git checkout. For an extracted application source tree, initialize a local repository and commit the extracted sources before building. The release files are written to dist/v1.0.6-linux.2/.

To rebuild the AppImage loader with a modified libfuse, extract the supplied type2-runtime, libfuse and squashfuse source archives. The runtime BUILD.md and scripts/docker/Dockerfile specify its build environment. The runtime's scripts/common/install-dependencies.sh applies its FUSE patch and builds the static libraries before scripts/build-runtime.sh links the loader. Pass the resulting x86-64 runtime to appimagetool using the same `--runtime-file` option as packaging/package.sh.
