# Build on Pop!_OS 26.04 x86-64

The target host provided GCC 15.2, Qt 6.10.2, ALSA 1.2.15.3 and Wayland 1.26. The commands below use package names from its resolute repositories.

```sh
sudo apt install build-essential cmake ninja-build pkg-config qt6-base-dev qt6-wayland libasound2-dev libwayland-dev python3
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
build/midiplusplus
```

For Clang select CC=clang and CXX=clang++ before configuring a fresh build directory. Windows continues to use MIDI++.sln. For release artifacts run `packaging/package.sh` from a committed source tree with git, wget, dpkg-deb, qmake6 and sha256sum available. Packaging downloads a SHA-256 pinned appimagetool. Playback runs offline. The Linux executable, generated protocols and all application code are built from source. Archive the matching source with every distribution.

## Device access

Check `test -w /dev/uinput && echo ready`. This host already granted access to the logged-in desktop user. If the device is missing, an administrator can load it with `sudo modprobe uinput`. Systems using systemd-logind can grant a seat-specific ACL by installing this single rule in /etc/udev/rules.d/70-midiplusplus-uinput.rules.

```udev
SUBSYSTEM=="misc", KERNEL=="uinput", TAG+="uaccess"
```

Reload rules with `sudo udevadm control --reload-rules`, then apply to this device with `sudo udevadm trigger --action=change --subsystem-match=misc --sysname-match=uinput`. Check the effective ACL from the active session. Access allows other programs under the same user to create virtual input devices. It grants no physical keyboard read permission. The packages leave device policy to the administrator. Launch MIDI++ under your regular desktop account.

Packaging also requires Debian source indexes (deb-src) for the distribution packages used in the AppImage. The packaging script retrieves matching sources for bundled Qt and other shared libraries and stores them under dist/corresponding-source, together with the AppImage runtime source and its FUSE build inputs. Keep this directory, the application source archive and SHA256SUMS with the packages. The AppImage expects a compatible x86-64 glibc, graphics stack, Wayland/X11 client runtime and ALSA userspace on the host.
