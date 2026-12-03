# MIDI++ v1.0.6-linux.1
December 4, 2026 · First unofficial native Linux release

MIDI++ plays MIDI files through the focused Roblox piano in Sober. This port of Zephkek's v1.0.6 keeps the C++ parser, tempo map, note pairing, track processing and transposition engine. A dedicated playback worker uses monotonic deadlines and sends keyboard events through Linux uinput. Playback works offline.

## Features and compatibility

- Load songs from the library or drop MIDI files into the Qt 6 window. Change tempo and key, mute or solo tracks, select sustain behavior, seek, pause, resume and repeat a song or A–B section.
- Use COSMIC focus monitoring to pause on focus loss. Global controls on the tested COSMIC desktop use compositor shortcuts bound to local IPC. Panic cancels playback and releases the virtual keyboard.
- Use the LCD, activity meters, velocity curve editor, light/dark themes and compact view. ALSA sequencer input is optional.
- The desktop acceptance session covered Pop!_OS 26.04 x86-64, COSMIC/Wayland and Roblox through Sober. The tester confirmed individual notes, simultaneous chords, fast repeats, sustain, tempo and duration changes, longer files, speed adjustment, seeking, pause/resume, global hotkeys, focus-loss pause, emergency stop and stuck-key prevention.

## Release verification and performance

All eight automated cases passed in GCC Release, Clang Debug, AddressSanitizer with UndefinedBehaviorSanitizer, and ThreadSanitizer. The two GUI cases each completed ten additional TSan runs. The shortcut portal now owns a private D-Bus connection, and the window drains its parsing and transposition work on exit after releasing the virtual keyboard.

On a Ryzen 5 5600 the Release build loaded five million channel events (2.5 million notes) in 108.7 ms with 80 MiB peak RSS. At 100 notes/s the internal recorder observed all 500 scheduled strikes with 0.061 ms p95 lateness. Dense cancellation ended with all keys up in 0.036 ms. These figures describe synthetic workloads.

Both binary formats passed an isolated Ubuntu 26.04 diagnostic load, IPC panic and shutdown check. The Debian package passed installation, upgrade from 1.0.6-1, and removal in an isolated copy of the target package environment.

## Known limitations

The kernel delivers virtual input to the focused seat. Focus changes and keyboard delivery are asynchronous. Outside COSMIC, manual targeting requires a configured emergency shortcut and explicit activation. The Linux client uses US physical key positions. Windows Typed output and MidiConnect remain outside this release. The original duration table cutoff above four million events limits held-note restoration after a seek. A synthetic loader benchmark measures internal throughput. Extreme Black MIDI registration, quantitative long-duration in-game drift, physical MIDI hardware and cross-distribution compatibility need separate validation.

See README.md for installation and upgrades, TESTING.md for test coverage and benchmarks/RESULTS.md for methodology and measurements. The release directory contains both binary formats, application source, dependency sources and SHA256SUMS.
