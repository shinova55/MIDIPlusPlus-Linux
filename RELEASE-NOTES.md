# MIDI++ Linux v1.0.6-linux.2 — First Public Release

This unofficial native Linux port of Zephkek’s MIDI++ plays MIDI files through a virtual keyboard and accepts ALSA sequencer input. The original C++ engine handles parsing, tempo changes, transposition and scheduling. The Qt 6 interface, uinput keyboard, COSMIC focus guard and local emergency stop run on Linux without Wine or Proton.

### Changes since Linux.1

- Choose **Keys** or **MidiConnect** for files and live input. In a compatible receiver, keypad frames carry pitch, velocity, releases and sustain. After focus loss, return to the same receiver and invoke the panic shortcut to deliver pending releases.
- Choose **System default**, **Light** or **Dark**. The application remembers both the appearance and output selection.
- Use the same-user controller to list and select songs, move through the playlist, read position and duration, seek to an absolute time, change speed, inspect output status or stop all keys.

### Downloads and first run

Download the package for your system and `SHA256SUMS` into the same directory. Verify the package before installing or executing it.

| Asset | Use |
|---|---|
| `midiplusplus-linux_1.0.6+linux.2-1_amd64.deb` | Install with APT on compatible x86-64 Debian-based systems. The Qt Core requirement is 6.10.2 or later. |
| `MIDIPlusPlus-v1.0.6-linux.2-x86_64.AppImage` | Run with bundled Qt on a compatible x86-64 desktop. Host runtime and device requirements still apply. |
| `MIDIPlusPlus-v1.0.6-linux.2-source.tar.gz` | Application source and build materials for commit `e13fe47`. |
| `MIDIPlusPlus-v1.0.6-linux.2-dependency-sources.tar` | Bundled dependency sources, distribution patches and AppImage loader sources. |
| `SHA256SUMS`, `RELEASE-NOTES.md` | Original build manifest and build-time notes. The manual acceptance results below supersede the pending receiver status in the immutable build-time notes. |

For the DEB:

```sh
deb=midiplusplus-linux_1.0.6+linux.2-1_amd64.deb
grep -F "  $deb" SHA256SUMS | sha256sum --check - && sudo apt install "./$deb"
midiplusplus --diagnostic-long
```

For the AppImage:

```sh
app=MIDIPlusPlus-v1.0.6-linux.2-x86_64.AppImage
grep -F "  $app" SHA256SUMS | sha256sum --check - && chmod +x "$app" && "./$app" --diagnostic-long
```

Use the regular desktop account. Check uinput access, bind the emergency stop and focus the target piano before playback. [Installation, device permissions and first song](https://github.com/shinova55/MIDIPlusPlus-Linux/blob/main/README.md)

### Performance

| Paired measurement | Linux.1 | Linux.2 |
|---|---:|---:|
| Five-million-event load, median | 111.8 ms | 114.0 ms |
| Peak RSS, median | 79.8 MiB | 80.0 MiB |
| Internal scheduling lateness, p95 | 0.0608 ms | 0.0606 ms |
| Recorded strikes per run | 500/500 | 500/500 |

GCC 15.2 Release on a Ryzen 5 5600, Pop!_OS 26.04. Five paired cached loads used identical file bytes. Three paired recorder runs each played 100 notes/s for five seconds. End-to-end game latency includes additional desktop and receiver processing. [Full measurements](https://github.com/shinova55/MIDIPlusPlus-Linux/blob/main/benchmarks/RESULTS.md)

### Verification and compatibility

All nine tests passed in GCC Release, Clang Debug, ASan/UBSan and TSan builds. The suite includes the mock receiver, virtual ALSA source and disconnect handling, GUI, controller and emergency stop. Both Linux.2 packages contain the same executable bytes as a fresh Release build from the accompanying application source archive.

Supervised testing on Pop!_OS 26.04 LTS, COSMIC/Wayland and Roblox via Sober passed for standard and dense Black MIDI files, both output modes, in-game MidiConnect reception, receiver panic after focus loss, automatic pause on window switches, pause/resume/seek, playback speed, emergency stop, stuck-note prevention and persistent System/Light/Dark appearance.

Physical USB MIDI keyboards await acceptance. Other receivers, distributions, full X11 sessions and desktop shortcut portals need additional testing. COSMIC uses compositor-configured shortcuts. The MidiConnect encoder caps note-ons at 48 per batch and has no receiver acknowledgement. Extreme-density registration and long-duration in-game timing remain unquantified. Older runtime libraries may require building from source with Qt 6.8 or newer. [Tests and acceptance](https://github.com/shinova55/MIDIPlusPlus-Linux/blob/main/TESTING.md)

Original MIDI++ by Zephkek and contributors. The Linux port is maintained by Shinova and distributed under GPL-3.0 with the original notices. [Upstream MIDI++](https://github.com/Zephkek/MIDIPlusPlus) · [License and credits](https://github.com/shinova55/MIDIPlusPlus-Linux/blob/main/packaging/copyright)
