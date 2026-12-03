# Linux port progress
2026-12-03. Source audit complete. Current milestone is native playback. Build, test and benchmark results pending. See PORTING_PLAN.md for architecture and host checks. Remaining work includes transport and delivery tests, Qt, compositor integration, live MIDI, benchmarking, packaging and manual Sober acceptance.

GCC 15 Release native engine builds. CTest captured the exact ten evdev transitions for C4/C#4 sharing T, a repeated C4 and a sustained pedal, including all releases. Real uinput creation/destruction probe passed without posting keyboard events. Sober acceptance remains pending. Upstream processor kept with a 256-event cancellation boundary and interruptible steady-clock deadlines.

Qt Widgets and COSMIC integration checkpoint. Wayland startup loaded the five-million-event fixture from the command line, handled IPC panic, persisted the playlist under an isolated config directory and exited on SIGTERM. The app checks COSMIC v1 activation state and the exact Sober app ID. Focus-loss playback still needs an in-game test. GlobalShortcuts was absent on this host. The composer shortcut fallback uses a user-only local socket.

The ALSA sequencer backend passed a virtual-port round trip on the target host. Qt enumerates clients and ports and offers explicit source selection, refresh and arming. Physical USB MIDI testing remains pending. Five Release CTest cases pass, including isolated GUI startup/loading, IPC, parser edge cases and scheduling. Core tests also passed in separate ASan/UBSan and TSan builds. See benchmarks/RESULTS.md. Release packaging and manual Sober acceptance in progress.

## Initial Sober acceptance — partially passed, 2026-12-03
The tester confirmed automatic MIDI file playback inside a Roblox piano through Sober, COSMIC/Wayland keyboard delivery, individual notes, chords and emergency stop. The short diagnostic allowed limited observation. Rapid repeats, sustain, automatic focus-loss pause, stuck-key prevention over extended playback, seeking, speed changes, complex and Black MIDI registration, and long-duration timing remain unverified in-game. Extended manual acceptance is deferred at the tester's request. Automated and packaging work continue independently.

An additional 50-second, three-track acceptance score lives in resources/diagnostic-50s.mid. The original diagnostic.mid remains available. TESTING.md gives the timeline and follow-up checks.
