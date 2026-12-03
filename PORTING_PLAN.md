# Unofficial Linux port of MIDI++ v1.0.6
Base b30e595, audited December 3, 2026. Zephkek and upstream contributors retain their copyright. The root LICENSE contains GPL version 3.

## Playback path and platform boundaries
MIDI++.cpp owns the Win32 message loop, file library, async loader, hotkeys and target selection. Song.cpp reads SMF/RMID bytes, merges track cursors by tick, applies tempo, pairs overlapping notes and builds parallel timestamp, packed event, duration and pedal arrays. Retain the representation and parser. Replace the file handle reader only.

Player.cpp owns the generation counter, mutable transport snapshot, worker, event batching, seek reconstruction, per-track activity and loop boundaries. Keep these algorithms. Replace QPC, waitable timers, AVRT, wake events and posted completion messages with a monotonic interruptible wait and portable completion notification. Bound batches for cancellation.

Output.cpp maps notes, tracks deferred/sostenuto releases, remaps velocity and implements the numpad MidiConnect stream. Preserve its keyboard sink. Input.cpp parses US key positions and owns the Windows asynchronous sender, foreground checks, ping, async modifier polling and SendInput dispatch. Implement a Linux uinput sink with explicit release and separate output failure reporting. The compositor routes events to the focused surface.

TranspositionCore.cpp depends on Input key costs and the OS layout for typed mappings. Keep the estimator and scoring. ConfigHandler.cpp validates JSON, initializes mappings and replaces files using MoveFileEx. Use XDG directories and atomic Linux replacement. Keep the bundled json.hpp.

LiveMidi.cpp selects KSMidi or WinMM. KSMidi.cpp uses SetupAPI, Windows Kernel Streaming and overlapped handles. Replace device transport with ALSA only after file playback. Widgets, Track, VelocityFrame, SplashScreen and LegitWindow use HWND, messages, GDI/GDI+, common controls and Windows resources. Use Qt Widgets and docs/ui-dark.png and ui-light.png for visual reference. Keep the Visual Studio v143 C++20 project, WinMM/AVRT/comctl32/gdiplus/msimg32 links and existing Windows backend.

## Host and integration
Verified Pop!_OS 26.04 x86-64, COSMIC Wayland, Ryzen 5 5600, 31 GiB usable memory. Sober 1.8.0 installed but no running Flatpak session at audit. User can write /dev/uinput. Portal introspection did not advertise GlobalShortcuts. Probe actual toplevel capability before enabling automatic focus protection. Provide compositor command bindings and explicit arming. Do not start in-game playback unattended.

## Build and verification order
Use GCC and a C++20 CMake target. Pop package indexes provide cmake, ninja-build, qt6-base-dev, qt6-wayland and libasound2-dev. First exercise original parser/player against recorded keyboard events and create/destroy a real virtual device without injecting input. Then validate transport, UI, compositor integration and ALSA. Benchmark scaled event fixtures in separate processes. Gate release packaging on validation and include source and license.
