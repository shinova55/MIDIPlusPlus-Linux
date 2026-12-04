# Linux port progress

See the final checkpoint below for current status. Earlier entries record the state at each milestone.

## Development checkpoints

2026-12-03. Source audit complete. Current milestone is native playback. Build, test and benchmark results pending. See PORTING_PLAN.md for architecture and host checks. Remaining work includes transport and delivery tests, Qt, compositor integration, live MIDI, benchmarking, packaging and manual Sober acceptance.

GCC 15 Release native engine builds. CTest captured the exact ten evdev transitions for C4/C#4 sharing T, a repeated C4 and a sustained pedal, including all releases. Real uinput creation/destruction probe passed without posting keyboard events. Sober acceptance remains pending. Upstream processor kept with a 256-event cancellation boundary and interruptible steady-clock deadlines.

Qt Widgets and COSMIC integration checkpoint. Wayland startup loaded the five-million-event fixture from the command line, handled IPC panic, persisted the playlist under an isolated config directory and exited on SIGTERM. The app checks COSMIC v1 activation state and the exact Sober app ID. Focus-loss playback still needs an in-game test. GlobalShortcuts was absent on this host. The compositor shortcut fallback uses a user-only local socket.

The ALSA sequencer backend passed a virtual-port round trip on the target host. Qt enumerates clients and ports and offers explicit source selection, refresh and arming. Physical USB MIDI testing remains pending. Five Release CTest cases pass, including isolated GUI startup/loading, IPC, parser edge cases and scheduling. Core tests also passed in separate ASan/UBSan and TSan builds. See benchmarks/RESULTS.md. Release packaging and manual Sober acceptance in progress.

## Initial Sober acceptance — partially passed, 2026-12-03
The tester confirmed automatic MIDI file playback inside a Roblox piano through Sober, COSMIC/Wayland keyboard delivery, individual notes, chords and emergency stop. The short diagnostic allowed limited observation. Rapid repeats, sustain, automatic focus-loss pause, stuck-key prevention over extended playback, seeking, speed changes, complex and Black MIDI registration, and long-duration timing remain unverified in-game. Extended manual acceptance is deferred at the tester's request. Automated and packaging work continue independently.

An additional 50-second, three-track acceptance score lives in resources/diagnostic-50s.mid. The original diagnostic.mid remains available. TESTING.md gives the timeline and follow-up checks.

## Packaging and verification checkpoint

Current milestone is release validation. The linux-port branch preserves upstream history through b30e595. GCC 15 Release and Clang 21 Debug each passed all eight CTest cases. GCC AddressSanitizer plus UndefinedBehaviorSanitizer also passed all eight. In a separate ThreadSanitizer build, six cases passed. GUI IPC and widget tests reported synchronization and thread-lifetime findings around the distribution's uninstrumented Qt, GLib and D-Bus libraries. Those two cases are open under TSan. No full GUI TSan pass is claimed.

Both native packages, matching application source, bundled dependency sources and SHA-256 manifest are in dist/. The Debian package dependencies resolved in an apt installation simulation on the target host. In a clean Ubuntu 26.04 userspace assembled with mmdebstrap, both the extracted Debian payload and extracted AppImage loaded the extended diagnostic (307 channel events), answered IPC status and panic and shut down on SIGTERM. No system installation was performed. Direct AppImage execution on Pop!_OS reported COSMIC focus support and the Sober window. Neither package smoke test started playback.

Timing and memory measurements cover all five requested event counts in benchmarks/RESULTS.md. The UI displays an LCD and activity meters, supports track settings, editable velocity curves and async transposition. The COSMIC backend matched the exact Sober app ID on this host. GlobalShortcuts binding on a portal-capable compositor, physical USB MIDI hardware, Windows compilation, and the deferred game acceptance list still need independent validation. MidiConnect and layout-dependent Windows typed-key output remain unsupported in the Linux interface.

## December 4 release stabilization
The tester completed extended manual acceptance on Pop!_OS 26.04, COSMIC/Wayland and Roblox through Sober. File playback, single notes and chords, rapid repeats, sustain, tempo and duration changes, speed adjustment, seek/pause/resume, longer files, focus-loss pause, hotkeys, emergency stop, stuck-key prevention and the Qt GUI passed in the tested experiences. This supersedes the partial December 3 result. Physical MIDI hardware, extreme Black MIDI game registration and quantitative game-side drift remain outside the reported coverage.

Final stabilization addressed private portal connection teardown, window job lifetime and scheduler timestamp range at minimum playback speed. The review followed parser bounds, worker cancellation and destruction, device write failure and cleanup, and the release of shared keys, modifiers and pedals on pause, panic and exit. The GUI cancels playback before closing the keyboard on focus loss. The production scheduler and musical mappings retain the behavior of the tested checkpoint.

Eight of eight automated cases passed in all four configurations, including instrumented Qt/D-Bus TSan. Each previously affected GUI test passed ten additional TSan runs. Release benchmarks cover 1,000 through five million channel events. The largest loaded in 108.708 ms with 81,868 KiB peak RSS. See benchmarks/RESULTS.md and TESTING.md. Physical USB input, shortcut binding on a portal-capable compositor, extreme in-game throughput, numerical game-side drift and Windows builds still need independent testing.

Release packaging completed. The versioned directory dist/v1.0.6-linux.1 contains the Debian package, AppImage, matching application and dependency sources, release notes and SHA-256 manifest. Both payloads passed the Ubuntu 26.04 diagnostic/IPC/shutdown smoke test. Direct AppImage capability detection passed on Pop!_OS. Debian installation, upgrade from the previous package and removal passed in a disposable package database and filesystem overlay. The GPL text matches upstream. Release preparation is complete for the tested target.

## v1.0.6-linux.2 development
Based on 0f3801a on feature/linux.2. File and ALSA playback now share selectable Keys/MidiConnect output. The encoder/recorder test covers full keypad frames, overflow counters, partial pedal values, transport and cleanup. GCC Release passed all nine cases at this checkpoint. Real receiver and physical keyboard acceptance remain pending.

The Linux.2 feature commits include three persisted Qt appearance modes, validated same-user controller IPC, ALSA channel/pedal/source-loss regression tests, deferred receiver cleanup and a native palette fallback. All nine CTest cases passed in GCC Release, Clang 21 Debug, GCC ASan/UBSan and TSan with instrumented Qt and libdbus. Five matched large-file runs yielded 113.997 ms median and 81,964 KiB median peak RSS. All three scheduling runs recorded 500 strikes, with median run p95 of 0.0606 ms. The native build tree is build-linux2 and the designated distribution directory is dist/v1.0.6-linux.2. Physical MIDI hardware and a compatible in-game MidiConnect receiver remain pending.
