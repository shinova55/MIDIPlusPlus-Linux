# MIDI++ Linux

[![Linux](https://img.shields.io/badge/platform-Linux-333333)](#system-requirements-and-compatibility)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599c)](CMakeLists.txt)
[![Qt 6](https://img.shields.io/badge/Qt-6-41cd52)](BUILD.md)
[![GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE)
[![GitHub release](https://img.shields.io/github/v/release/shinova55/MIDIPlusPlus-Linux)](https://github.com/shinova55/MIDIPlusPlus-Linux/releases/latest)

MIDI++ Linux plays a MIDI file on a virtual piano by pressing the keys for each note and releasing them on time. It can also translate live ALSA MIDI input. This unofficial port retains Zephkek’s C++ playback engine and runs natively on Linux with a Qt 6 interface, without Wine or Proton.

**[Download the latest release](https://github.com/shinova55/MIDIPlusPlus-Linux/releases/latest)** · [First-time setup](#getting-started) · [Troubleshooting](TROUBLESHOOTING.md)

## Contents

[Downloads](#downloads) · [Features and screenshots](#features-and-screenshots) · [Requirements and compatibility](#system-requirements-and-compatibility) · [Installation](#installation) · [Keyboard permissions](#keyboard-permissions) · [Getting started](#getting-started) · [Roblox and Sober](#roblox-and-sober) · [Output modes](#keys-and-midiconnect) · [Live MIDI](#playing-with-a-midi-keyboard) · [Controller](#local-controller) · [Building](#building-from-source) · [Benchmarks](#performance) · [Tests and limitations](#testing-and-known-limitations) · [Contributing](#contributing-and-license) · [Credits](#credits-and-references)

## Downloads

| Linux.2 release asset | Choose it for |
|---|---|
| `midiplusplus-linux_1.0.6+linux.2-1_amd64.deb` | A menu launcher, dependency checks and updates through APT on compatible x86-64 systems. |
| `MIDIPlusPlus-v1.0.6-linux.2-x86_64.AppImage` | A standalone executable with bundled Qt libraries and platform plugins. |
| `MIDIPlusPlus-v1.0.6-linux.2-source.tar.gz` | The application source, build instructions, tests, packaging scripts and license for this binary release. |
| `MIDIPlusPlus-v1.0.6-linux.2-dependency-sources.tar` | Corresponding sources for bundled libraries and the AppImage loader. Use alongside the application source when rebuilding or redistributing. |
| `SHA256SUMS` | Checksums for both packages, both source archives and the original release notes. |
| `RELEASE-NOTES.md` | Notes recorded when the binaries were built. The GitHub release description includes subsequent in-game acceptance. |

## Features and screenshots

- Open or drop `.mid` and `.midi` files, add a library folder, mute or solo tracks and view per-track activity. The dedicated playback thread schedules events against a monotonic clock while the interface loads scores asynchronously.
- Play, pause, seek, restart, change speed or loop a song or an A–B section. Guarded playback supports automatic advance. Choose a compact layout or save a System, Light or Dark appearance.
- Use 61-key or 88-key mappings, repeated-note correction, manual transposition, and mode-specific velocity and pedal controls. Select Keys or MidiConnect for file or live input.
- Route input through a Linux virtual keyboard. On the tested COSMIC session the focus guard pauses when Sober loses focus. A same-user controller provides transport commands and emergency stop.

| Light • Keys | Dark • MidiConnect |
|---|---|
| ![Linux interface in Light mode with the diagnostic score and Keys output](docs/linux-light.png) | ![Linux interface in Dark mode showing the MidiConnect output selector](docs/linux-dark.png) |

Both screenshots show the Linux.2 Qt window with the included 50-second diagnostic loaded.

## System requirements and compatibility

Release binaries target **Linux x86-64**. Playback requires a graphical desktop, a kernel with evdev and uinput virtual keyboard support, write access to `/dev/uinput` and a private user runtime directory. Live input also needs ALSA sequencer support. No physical MIDI keyboard is needed for file playback. The application uses the desktop session bus for shortcut portal discovery. COSMIC focus detection needs the supported toplevel protocol. No minimum kernel version has been established by testing.

The DEB requires glibc ≥ 2.38, libstdc++6 ≥ 13, Qt Core ≥ 6.10.2, the declared Qt GUI, Widgets, Network and D-Bus libraries, ALSA, Wayland client ≥ 1.20 and qt6-wayland. The AppImage bundles Qt and still uses host graphics, C/C++ runtime, ALSA and display libraries. Both Qt Wayland and XCB plugins are included. Full X11 session acceptance remains open.

| Environment | Evidence for this release family |
|---|---|
| Pop!_OS 26.04 LTS, COSMIC/Wayland | Tested with Sober, both outputs, focus changes and emergency stop. Primary target. |
| Ubuntu 26.04 x86-64 | Package smoke tests in isolated userspace. Full desktop and in-game acceptance pending. |
| Debian | Untested. Check APT dependencies for the exact suite. A source build needs Qt ≥ 6.8. |
| Linux Mint | Untested. Check the Ubuntu base and Qt ABI before choosing the DEB. |
| Fedora | Untested. Source build or a compatible AppImage. |
| Arch Linux | Untested. Source build or a compatible AppImage. |
| Manjaro | Untested. Verify the installed Qt version and host libraries. |
| openSUSE | Untested. Check the release’s Qt and graphics stack. |
| Bazzite | Host integration requires verification, including device ACLs and compositor bindings. |
| Other immutable distributions | May require host-specific udev setup and an application environment with device access. |
| NixOS | Requires adaptation for dynamic library paths or an AppImage-compatible environment. |

## Installation

### Debian package

Download the DEB and its checksum manifest together. Run these commands in a new download directory.

```sh
base=https://github.com/shinova55/MIDIPlusPlus-Linux/releases/download/v1.0.6-linux.2
deb=midiplusplus-linux_1.0.6+linux.2-1_amd64.deb
curl -fLO "$base/$deb" && curl -fLO "$base/SHA256SUMS"
grep -F "  $deb" SHA256SUMS | sha256sum --check - && sudo apt install "./$deb"
```

Open **MIDI++ Piano** from the application menu or run `midiplusplus`. To update, quit MIDI++, verify the new package and install it with the same APT command. An `_apt` notice about unsandboxed **local file access** can appear when the download directory is private. If APT reports successful installation, that notice is harmless. Keep your home directory private. For unresolved dependencies, update the package index and use `apt install --simulate "./$deb"` to inspect the resolver before proceeding. Older suites may need a source build. To uninstall, use `sudo apt remove midiplusplus-linux`.

### AppImage

```sh
base=https://github.com/shinova55/MIDIPlusPlus-Linux/releases/download/v1.0.6-linux.2
app=MIDIPlusPlus-v1.0.6-linux.2-x86_64.AppImage
curl -fLO "$base/$app" && curl -fLO "$base/SHA256SUMS"
grep -F "  $app" SHA256SUMS | sha256sum --check - && chmod +x "$app" && "./$app"
```

Direct execution uses the host’s FUSE device and mount support. If mounting is unavailable, run `"./$app" --appimage-extract` in a fresh directory and then `./squashfs-root/AppRun`. Both launch methods need the same host libraries and keyboard permissions. To update, quit the GUI and replace your launcher path with the new verified file. To uninstall, remove the downloaded AppImage or its extracted directory and any shortcuts you created.

Both packages preserve settings and playlists under `${XDG_CONFIG_HOME:-$HOME/.config}/midiplusplus/`. Back up this directory before upgrading. To import a Windows configuration on first launch, put a copy of `config.json` beside the executable or in the Linux config directory with the GUI closed. Existing Linux settings take precedence. Re-select local library paths.

## Keyboard permissions

Run `test -w /dev/uinput && echo ready` as the desktop user. If it prints **ready**, continue to playback. Otherwise follow the [device setup and removal instructions](BUILD.md#device-access). The scoped udev rule grants the active local seat access to the virtual input device. Programs running as that user can then generate desktop input. Keep the GUI under the ordinary user account. Neither package installs a device rule automatically.

## Getting started

1. Launch MIDI++ Piano. Click **Add MIDI files…**, **Add library folder…**, or drop a file on the window. Select a song. For a first run, `midiplusplus --diagnostic-long` opens the included test score.
2. Choose **Keys** for a piano with computer-keyboard controls, or **MidiConnect** for a piano with its receiver enabled. In Keys mode, match **88 keys**, the pedal setting and the keyboard layout to your piano. The default mappings use US physical key positions.
3. Open the piano. On the tested COSMIC setup keep **Sober only** checked. Click **Play** and focus the piano during the three-second countdown.
4. Use **Play/Pause** or the play-pause shortcut to pause and resume. **Tempo** changes speed from 0.10× to 4.00×. Drag and release the timeline or use **−10s** and **+10s** to seek. Use **Set A**, **Set B** and the loop menu to repeat a passage.
5. **Stop all keys** cancels playback and arming, releases output, disconnects live input and rewinds. Configure a global panic shortcut before playing into another application.

## Roblox and Sober

The maintainer tested Roblox through Sober on Pop!_OS 26.04 COSMIC/Wayland. Start Sober, open a piano experience that permits automated playback, and run `midiplusplus --capabilities`. Check `cosmic_focus`, `sober_window` and `uinput_writable`. The guard recognizes the activated `org.vinegarhq.Sober` window. Use **Sober only** and focus the piano before arming completes. On focus loss, MIDI++ pauses and closes keyboard output. Resume explicitly from the intended piano.

Bind these commands in COSMIC’s custom keyboard shortcuts. An AppImage binding needs the absolute path to the executable. F1–F4 also work inside the GUI with the default configuration. On desktops offering the GlobalShortcuts portal, **Bind shortcuts…** requests desktop bindings.

| Default / suggested binding | Command |
|---|---|
| F1 • play or pause | `midiplusplus --control play-pause` |
| F2 • back ten seconds | `midiplusplus --control seek-backward` |
| F3 • forward ten seconds | `midiplusplus --control seek-forward` |
| F4 • emergency stop | `midiplusplus --control panic` |

If MidiConnect notes remain held after switching windows, return to the **same receiver** and press the panic shortcut while Sober is focused. Explicit rearming also sends pending releases. If the program exited before delivery, use the receiver’s own reset. A missing focus protocol prevents guarded playback. Manual mode requires clearing **Sober only** deliberately and sends input to whichever window has focus. Test the panic binding first.

MIDI++ delivers ordinary OS keyboard events and leaves Roblox and Sober untouched. This independent project has no affiliation with either. Follow the rules of the chosen experience.

## Keys and MidiConnect

| | Keys | MidiConnect |
|---|---|---|
| Destination | Piano accepting normal letters, digits and modifier combinations | An enabled receiver that understands the upstream keypad protocol |
| Pitch and velocity | 61/88-key mappings. Optional velocity keys and a 32-level curve need matching piano controls. | Keypad multiply and four base-12 digits encode pitch and velocity. Zero velocity releases the pitch. |
| Pedals | Configurable sustain key and modes, plus sostenuto emulation | Dedicated CC64 sustain frames. CC66 emulation is specific to Keys. |
| Transposition | Manual shift and automatic analysis with configured piano transpose keys. Start the piano at zero transpose. | Manual file transposition. |
| Stopping | Releases held keys, modifiers and pedal | Resets tracked notes and sustain when the receiver can receive input. Frames have no acknowledgement. |

Changing **Output** stops playback and disconnects live input. The chosen output and appearance persist. The upstream MidiConnect encoder admits up to 48 note-ons per dispatch batch. Inspect `midiconnect_dropped` in controller status for excess onsets. [Receiver project](https://github.com/LordHenryVonHenry/RobloxMidiConnect)

## Playing with a MIDI keyboard

1. Connect a USB MIDI keyboard or digital piano. With the ALSA utilities installed, run `aconnect -i` to list readable sources and `aseqdump -l` to list ports.
2. Substitute the displayed client and port for `CLIENT:PORT` in `aseqdump -p CLIENT:PORT`. Play a note or press a pedal to check incoming events. Press Ctrl+C to finish.
3. In MIDI++, choose **Refresh**, select the readable **Live MIDI** source and choose **All channels** or **Ch 1** through **Ch 16**. Choose an output and pedal mode, click **Enable input**, and focus the piano within three seconds.
4. Use **Stop all keys** to disconnect. Reselect and rearm the device after unplugging. Virtual ALSA tests cover notes, velocity, channel filtering, pedals and source removal with notes held. Physical hardware acceptance is still open. [Report your keyboard model and results](CONTRIBUTING.md).

## Local controller

Run commands as the owner of the GUI session. The Unix socket is user-only and checks peer credentials. It has no network listener.

```sh
midiplusplus --control list-songs
# Copy an id from the list, then substitute it for SONG_ID
midiplusplus --control select-song SONG_ID
midiplusplus --control current-song
midiplusplus --control duration
midiplusplus --control position
midiplusplus --control speed
midiplusplus --control set-speed 1.25
midiplusplus --control seek-ns 10000000000
midiplusplus --control previous
midiplusplus --control next
midiplusplus --control output-mode
midiplusplus --control status
midiplusplus --control panic
```

The seek example moves to 10 seconds in a song at least that long. Previous and next require an adjacent entry. [Complete command reference](docs/CONTROLLER.md)

## Building from source

Install the [development dependencies for your distribution](BUILD.md), then use a release checkout.

```sh
git clone https://github.com/shinova55/MIDIPlusPlus-Linux.git
cd MIDIPlusPlus-Linux
git switch --detach v1.0.6-linux.2
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
build/midiplusplus
```

CMake 3.20+, a C compiler, a C++20 compiler, Qt ≥ 6.8, Linux input headers, ALSA, Wayland development tools and Python 3 for tests are required. The packaged app already contains a compiled executable. [Source install, uninstall and dependency source instructions](BUILD.md)

## Performance

| Measurement | Linux.1 | Linux.2 |
|---|---:|---:|
| Five-million-event load, median | 111.8 ms | 114.0 ms |
| Peak RSS, median | 79.8 MiB | 80.0 MiB |
| Internal scheduling lateness, p95 | 0.0608 ms | 0.0606 ms |
| Strikes recorded per run | 500/500 | 500/500 |

On a Ryzen 5 5600 with Pop!_OS 26.04 and GCC 15.2 Release, five paired runs loaded the same cached fixture of 2.5 million notes. Three paired five-second runs at 100 notes/s measured the Keys recorder against scheduled deadlines. The table reports the median run p95. Desktop delivery and game registration add latency beyond this measurement. [Fixtures, raw measurements and methodology](benchmarks/RESULTS.md)

## Testing and known limitations

All nine automated tests passed in GCC Release, Clang Debug, combined AddressSanitizer/UndefinedBehaviorSanitizer and ThreadSanitizer builds. Coverage includes the mock receiver, virtual ALSA sequencer, GUI, local IPC and emergency stop. The release executables in both package formats match the executable rebuilt from the corresponding Linux.2 sources byte for byte. [Test details](TESTING.md)

Manual acceptance on COSMIC/Wayland with Sober passed for standard and dense Black MIDI files, Keys and MidiConnect, in-game receiver compatibility, panic after focus loss, window-switch pause, transport, seeking, speed changes, stuck-note prevention and all three persistent appearance modes. These results cover the tested receiver and scores. Physical keyboards, other receiver versions and desktops, extreme-density note registration and quantitative long-duration in-game timing still need measurements. The compositor can change focus between detection and event delivery. Use the device and focus diagnostics if a piano receives no notes. [Troubleshooting](TROUBLESHOOTING.md)

## Contributing and license

Bug reports, feature requests, compatibility reports and focused pull requests are welcome. [Contribution guide](CONTRIBUTING.md) · [Security reporting](SECURITY.md) · [Change history](CHANGELOG.md)

This independent Linux port preserves the original GPL-3.0 application and upstream notices. Redistributors can obtain the application and dependency source archives beside the binaries. Notices for bundled libraries and the AppImage loader travel in the package payload. [GPL-3.0](LICENSE) · [Attribution](packaging/copyright) · [Dependency licenses](packaging/licenses)

## Credits and references

- Original MIDI++ engine and Windows application by Zephkek and upstream contributors. [MIDI++](https://github.com/Zephkek/MIDIPlusPlus)
- MIDI++ Linux maintained by Shinova (Alice). [Linux repository](https://github.com/shinova55/MIDIPlusPlus-Linux)
- Comparative engineering reference. [dim-ghub’s Linux fork](https://github.com/dim-ghub/MIDIPlusPlusLinux)
- Related MIDI-to-keyboard and virtual piano projects reviewed as references. [miditoqwerty-rs](https://github.com/ArijanJ/miditoqwerty-rs) · [VITL Piano Desktop](https://github.com/RandomGuy-VN/VITL-PIANO-DESKTOP)
- Interface toolkit, MIDI input and virtual keyboard documentation. [Qt](https://doc.qt.io/) · [ALSA](https://www.alsa-project.org/) · [Linux uinput](https://docs.kernel.org/input/uinput.html)
- Tested Roblox runtime. [Sober](https://sober.vinegarhq.org/)
