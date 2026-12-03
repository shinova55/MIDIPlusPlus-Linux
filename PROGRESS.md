# Linux port progress
2026-12-03. Source audit complete. Current milestone is native playback. Build, test and benchmark results pending. See PORTING_PLAN.md for architecture and host checks. Remaining work includes transport and delivery tests, Qt, compositor integration, live MIDI, benchmarking, packaging and manual Sober acceptance.

GCC 15 Release native engine builds. CTest captured the exact ten evdev transitions for C4/C#4 sharing T, a repeated C4 and a sustained pedal, including all releases. Real uinput creation/destruction probe passed without posting keyboard events. Sober acceptance remains pending. Upstream processor kept with a 256-event cancellation boundary and interruptible steady-clock deadlines.

Qt Widgets and COSMIC integration checkpoint. Wayland startup loaded the five-million-event fixture from the command line, handled IPC panic, persisted the playlist under an isolated config directory and exited on SIGTERM. The app checks COSMIC v1 activation state and the exact Sober app ID. Focus-loss playback still needs an in-game test. GlobalShortcuts was absent on this host. The composer shortcut fallback uses a user-only local socket.
