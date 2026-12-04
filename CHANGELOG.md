# Unofficial Linux changes

## 2026-12-03 · based on Zephkek MIDI++ v1.0.6 (b30e595)

Ported file I/O, configuration replacement and the playback wait/wake path to Linux. Kept the original packed song representation, tempo merge, transposition scorer, sink logic, track activity, seek restoration and transport state. Linux uses interruptible absolute steady-clock deadlines, bounds dispatch to 256 events per pass and writes key edges to uinput. Added COSMIC focus monitoring, local IPC, Qt Widgets, XDG persistence, ALSA sequencer input, deterministic tests, benchmarks and native packaging. Added track-count and duration checks, and reject asynchronous format 2 input. Windows source and project remain present. Windows compilation and performance comparison are pending.

Added the 50-second diagnostic and passage guide after the first partially successful Sober acceptance test. Batched evdev writes preserve individual SYN_REPORT boundaries. Modified-key releases carry the upstream Shift/Ctrl release behavior. Added automatic ALSA device-list updates, focus-aware piano counter-transposition, status diagnostics, portal discovery and release packaging validation.

## v1.0.6-linux.1 · 2026-12-04

First unofficial Linux release. Extended manual acceptance passed on Pop!_OS/COSMIC/Wayland with Sober. Window shutdown waits for both parsing and transposition jobs after stopping playback and releasing keys. The portal owns its session-bus connection. Duration validation reserves room for scheduling at 0.1× speed. The release packages carry the Linux revision, full license notices and matching source archives.

## v1.0.6-linux.2 · 2026-12-04

Added selectable upstream MidiConnect output for files and ALSA input, pending receiver cleanup on guarded reactivation, keypad-frame regression tests and a virtual-port disconnect test. Added native System, Light and Dark appearance choices and extended same-user Unix controller commands for library selection, time, speed and output status. This revision retains the existing engine, scheduler and transport backends.

Public acceptance confirmed both outputs in Sober, including MidiConnect receiver recovery after focus loss, dense file playback, transport and persistent appearance. The verified Linux.2 binary/source set remains tied to e13fe47. Physical MIDI hardware testing remains open.
