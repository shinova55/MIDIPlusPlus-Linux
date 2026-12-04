# Verification

Run CTest using BUILD.md. The parser tests cover format 0/1, SMPTE division, tempo metadata, pedal, running status, VLQ and incomplete records. The upstream parser accepts some truncated tracks up to the last complete event. Independent format 2 sequences are unsupported. The engine test checks exact pedal, retrigger and modifier transitions using a recorder. The timing benchmark sends to the same recorder. The ALSA integration case creates a temporary software MIDI source, subscribes and verifies both key edges. CTest skips it if the kernel sequencer is unavailable. The GUI IPC test runs in temporary XDG directories. No automated test sends notes to the desktop.

For the hardware-free uinput lifecycle check, run `build/engine-test --probe`. For separate sanitizer runs, configure fresh trees with CMAKE_BUILD_TYPE=Debug and CMAKE_CXX_FLAGS set to `-fsanitize=address,undefined -fno-omit-frame-pointer` or `-fsanitize=thread -fno-omit-frame-pointer`. Benchmark generation and measured timings are in benchmarks/RESULTS.md.

## Supervised Sober acceptance

Use an experience that permits automated playing. Configure the panic shortcut first. Launch `midiplusplus --diagnostic`, enable 88 keys and select Pedal. Choose Play, then focus Sober within three seconds. Listen for a rising C-D-E, a shifted C sharp, a low Ctrl note, a sustained C major chord, four repeated Cs and a fast rising phrase. The bundled sequence is short. Select song loop to test focus loss, pause, resume, seek, stop and application exit while notes are active. Switching away with Sober only enabled should silence and pause. Returning requires another Play command. Repeat with a tempo-changing file and a multitrack song. Increase density gradually while listening for missing retriggers. Record the experience, modes, observed notes and any stuck keys. The recorder cannot confirm registration inside Roblox.

## Linux.1 Sober result and extended diagnostic

**Extended in-game acceptance passed on December 4, 2026.** The tester used Pop!_OS 26.04, COSMIC on Wayland, Sober and a Roblox piano. Automatic MIDI file playback, single notes, simultaneous chords, rapid repeats, sustain, tempo changes, varying durations, speed adjustment, seeking, pausing, resuming and longer songs all behaved as intended. The tester also confirmed the native Qt interface, pause on focus loss, global hotkeys, emergency stop and stuck-key prevention during the session. The earlier short test on December 3 was a partial pass.

Physical MIDI hardware, extreme Black MIDI in-game registration, a quantitative long-duration drift comparison and desktop environments outside COSMIC require separate evidence.

Load resources/diagnostic-50s.mid directly or run `midiplusplus --diagnostic-long`. The file uses MIDI format 1, three tracks, 480 ticks per quarter note and 96 beats in 4/4. Select Pedal for the sustain comparison. All pitches fit the default 61-key mapping.

| Elapsed time | Passage | Listen or look for |
|---|---|---|
| 0–8 s | Single-note scale | Ascending then descending notes at 120 BPM |
| 8–16 s | Chord progression | Four three-note chords with gaps |
| 16–22.4 s | Sixteenth-note repeats at 150 BPM | 32 repeated Cs, then 32 alternating C and C-sharp strikes sharing one physical key |
| 22.4–32.4 s | Pedal comparison at 96 BPM | First arpeggio dry, second with CC64 held, then a pedal release and gap |
| 32.4–40.4 s | Mixed durations | Short and held melody notes against sustained bass |
| 40.4–50 s | Two-track finale at 100 BPM | Melody and harmony play together, followed by silence |

During later testing, switch away mid-chord and check for silence, automatic pause and explicit resumption. Seek forward and backward, change speed, pause/resume, close the player while holding notes and check for lingering notes or modifiers. Test personal multitrack and Black MIDI files separately for missing or delayed game notes. Measure long-duration drift against a reference over an extended song. These steps can be reused for future regression testing. The tests and measurements in benchmarks/RESULTS.md describe the Linux engine.

## Historical build and package matrix, 2026-12-03

Eight CTest cases passed with GCC Release, Clang Debug and GCC ASan/UBSan on the target system. The GUI tests exercise file loading, playlist persistence, theme and compact mode, mute/solo control changes, seek, panic and IPC. Transport tests cover held-note restoration, A–B looping, track selection, speed changes and cancellation during dense dispatch. The diagnostic fixture test checks all 50 seconds, track count, note count, tempo map and pedal events.

Six cases passed in the separate GCC TSan build. Two GUI tests (gui-ipc and widgets) reported issues involving QDBusConnection, posted Qt events, GLib and QThread lifetime with distro libraries lacking TSan instrumentation. An application-only rerun ignoring uninstrumented modules still reported QThread lifetime findings. An instrumented Qt/GLib/D-Bus environment is needed to resolve the GUI findings. The CI TSan job covers core playback, parser, timing, transport, ALSA sequencer and fixture validation. Other jobs exercise the GUI.

Both extracted package payloads loaded the long score in an isolated Ubuntu 26.04 filesystem without access to input hardware. IPC reported 307 events, zero submitted keys, and idle playback. Both handled panic and orderly termination. The AppImage also executed directly on Pop!_OS. Debian installation was simulated with apt. Physical USB hardware and desktop portal shortcut registration remain unverified.

## v1.0.6-linux.1 release validation · December 4

All eight CTest cases passed under GCC 15.2 Release, Clang 21 Debug, GCC AddressSanitizer with UndefinedBehaviorSanitizer, and a separate GCC ThreadSanitizer build. ALSA used a software sequencer port. The real uinput create/destroy probe passed. The diagnostic score and recorder tests cover keyboard transitions without generating desktop keystrokes. Window tests also close during transposition and immediately after opening an invalid MIDI file.

The original distribution-library TSan run reported posted-event synchronization and QThread lifetime issues. Rebuilding Qt 6.10.2 and libdbus 1.16.2 with TSan exposed a lock-order inversion between libdbus's bus registry and its connection lock during session-bus creation and teardown. The portal now opens the advertised session address directly with a uniquely named private connection and disconnects on teardown. The application owns and drains its window worker pool. The offscreen sanitizer Qt build uses its native Unix event dispatcher and a sanitizer-visible thread completion path. The shipping build uses the distribution Qt and its normal desktop plugins. Both previously affected tests also passed ten consecutive runs apiece with a private session bus, default TSan checks and zero suppressions.

To reproduce the full TSan run on the target distribution, enable deb-src indexes and install the build dependencies in BUILD.md plus dpkg-dev, dbus-daemon, libdbus-1-dev, libexpat1-dev, libxkbcommon-dev, libpng-dev and libbrotli-dev.

```sh
deps="$PWD/build-tsan-deps"
scripts/build-tsan-deps.sh "$deps"
flags="-fsanitize=thread -fno-omit-frame-pointer"
cmake -S . -B build-tsan-full -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_PREFIX_PATH="$deps/install" -DQT_HOST_PATH=/usr \
  -DCMAKE_CXX_FLAGS="$flags" -DCMAKE_C_FLAGS="$flags"
cmake --build build-tsan-full --parallel
dbus-run-session -- env LD_LIBRARY_PATH="$deps/dbus-san/lib:$deps/install/lib" \
  QT_PLUGIN_PATH="$deps/install/plugins" ctest --test-dir build-tsan-full --output-on-failure
```

Both packages loaded the 50-second diagnostic from their installed resource paths in an isolated Ubuntu 26.04 filesystem assembled with mmdebstrap. The Debian executable and extracted AppImage each reported 307 events, zero key edges and idle playback, accepted IPC panic and exited on SIGTERM. The AppImage also executed directly on Pop!_OS and detected COSMIC focus support. The executable in both formats matched the Release build byte for byte.

Apt resolved the Debian dependencies on the target host. In a disposable filesystem overlay with a copy of the host package database, dpkg installed the previous 1.0.6-1 package, upgraded it to 1.0.6+linux.1-1, and removed it. The executable disappeared and a per-user configuration marker remained. System triggers were deferred for this isolated test. The release manifest covers the packages, application and dependency sources, and release notes.

## Linux.2 acceptance boundary

The mock MidiConnect receiver checks keypad tap pairs, frame boundaries and base-12 values independently. Tests cover pitch extremes, velocities, CC64, batch drops, reset, file transport, seek restoration, shutdown and deferred reset after loss of output. The virtual ALSA source exercises enumeration, filtering, overlapping note-ons, zero-velocity note-off, CC64/66, switching output with a key held, and removal of a source port with a note and pedal active. GUI tests cover output and appearance persistence, IPC IDs and quoted filenames, argument bounds, IPC permissions, transport queries and emergency stop.

The maintainer completed manual Linux.2 acceptance on Pop!_OS 26.04 LTS with COSMIC/Wayland and Roblox through Sober. Standard and dense Black MIDI playback, pause/resume, seeking, playback speed, emergency stop, automatic pause on window switches and stuck-note prevention passed. Both Keys and MidiConnect worked in the tested experience, including receiver panic after focus loss. System, Light and Dark appearances and persistence passed.

Physical USB hardware acceptance is pending. Virtual ALSA tests exercise the software sequencer path. For a hardware report, include the keyboard model, ALSA port, channel, pedals and unplug/reconnect behavior. Receiver versions, Num Lock combinations, extreme note registration and numerical long-duration in-game latency still need independent measurements.

December 4 Linux.2 verification passed all nine cases with GCC 15.2 Release, Clang 21 Debug, GCC ASan/UBSan with leak detection, and GCC TSan with matching instrumented Qt/libdbus. The ALSA sequencer case ran on this host. Repeat the build commands above using separate trees for each configuration. The widget test checks the effective light and dark palette as well as persisted selections. See benchmarks/RESULTS.md for paired runs on the same host.

For publication, both immutable package sets passed their original SHA256SUMS. Both application archives matched the Git archive for their release commits. A fresh GCC Release build from the Linux.2 source asset passed all nine tests and produced the same executable bytes as both packaged copies. This comparison applies to the executable inside each package.
