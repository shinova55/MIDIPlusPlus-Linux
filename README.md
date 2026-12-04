# MIDI++ v1.0.6-linux.2

An unofficial native port of Zephkek’s MIDI++ v1.0.6 for playing MIDI files on Roblox pianos through Sober. It uses the original C++ parser, player, transposition engine and keyboard mapping logic. Qt 6 provides the interface and Linux uinput supplies keyboard events. See TESTING.md for the supervised game check and PROGRESS.md for current validation.

## Install and play

Choose the Debian package or the AppImage for x86-64. From the complete release directory run `sha256sum -c SHA256SUMS`. Check keyboard access using `test -w /dev/uinput && echo ready`. See BUILD.md for the scoped device permission setup.

```sh
sudo apt install ./midiplusplus-linux_1.0.6+linux.2-1_amd64.deb
midiplusplus --diagnostic
```

Or run the AppImage directly.

```sh
chmod +x MIDIPlusPlus-v1.0.6-linux.2-x86_64.AppImage
./MIDIPlusPlus-v1.0.6-linux.2-x86_64.AppImage --diagnostic
```

Add files or a library folder, or drop .mid and .midi files into the window. Select a song, click Play and focus the piano within three seconds. Keep Sober only enabled for COSMIC focus monitoring. The song pauses on loss of Sober focus. Choose the same 61-key or 88-key layout and pedal behavior as your piano. Set A and B at the desired timeline positions for section looping. Track mute and solo operate per track. Click Velocity to edit a 32-level velocity curve.

Bind these commands to custom shortcuts in your compositor. For an AppImage use its absolute path as the executable. Commands go to the existing per-user instance.

| Suggested key | Command |
|---|---|
| F1 | `midiplusplus --control play-pause` |
| F2 | `midiplusplus --control seek-backward` |
| F3 | `midiplusplus --control seek-forward` |
| F4 | `midiplusplus --control panic` |

Stop cancels the countdown and playback, disconnects live MIDI, releases keys and returns to the beginning. SIGINT and SIGTERM request an orderly shutdown. On abrupt process death the kernel closes the virtual device. Game-side release handling after a crash needs testing.

## Output and appearance

Choose **Keys** for ordinary letter-key pianos or **MidiConnect** for a piano with a compatible receiver enabled. The selected output applies to files and to the explicitly armed ALSA source. Changing it stops playback and disconnects live input. Appearance offers **System default**, **Light** and **Dark** through Qt's desktop color-scheme API. Both choices persist in config.json. Existing darkMode values −1, 0 and 1 select System, Light and Dark respectively.

MidiConnect uses ordinary keypad taps. Upstream MIDI++ sends keypad multiply followed by four base-12 digits carrying pitch and velocity. Note-off uses velocity zero. CC64 uses the dedicated sustain frame. CC66 emulation, velocity-key mappings and automatic piano counter-transposition apply to Keys. Manual file transposition also works with MidiConnect. The upstream limit of 48 note-ons per dispatch batch is visible through the cumulative `midiconnect_dropped` field. The original receiver project describes Piano Rooms as its target. Linux receiver acceptance is pending. [Receiver project](https://github.com/LordHenryVonHenry/RobloxMidiConnect) · [Upstream encoder](https://github.com/Zephkek/MIDIPlusPlus/blob/b30e5954acac89f4970eba74604a7c63067d7591/MIDI%2B%2B/Output.cpp)

When the guard observes focus loss it closes the virtual keyboard. Frames already delivered may have left notes or a pedal latched in the receiver. Return to the same receiver and invoke panic with the compositor shortcut, or explicitly rearm MidiConnect, to send pending releases. Keypad delivery has no acknowledgement. If the application exits while focus or the device is unavailable, use the receiver's own reset. Test Num Lock behavior in the chosen experience.

## Local controller commands

Use `midiplusplus --control COMMAND [ARG]` from the same desktop account. The endpoint is a private Unix socket under XDG_RUNTIME_DIR. Queries return one JSON object. Mutations exit zero on acceptance, and invalid commands exit 2. A song selection loads asynchronously and starts paused. Poll current-song or status for completion.

| Command | Result or argument |
|---|---|
| status | Transport, speed, duration, focus and output counters |
| current-song | Loaded song ID and absolute path, or null |
| list-songs | Playlist entries with stable path-based IDs |
| select-song ID | Select an ID returned by list-songs |
| previous, next | Select an adjacent song within the playlist |
| duration, position | Integer nanoseconds in duration_ns or position_ns |
| seek-ns N | Absolute integer nanoseconds from zero through song duration |
| speed, set-speed RATE | Read or set 0.10–4.00× with up to two decimal places |
| output-mode | Keys or MidiConnect |
| panic, stop | Cancel playback/arming, release output and rewind |
| play-pause, seek-forward, seek-backward | Existing toggle and ±10-second controls |

## Configuration and compatibility

Settings and the playlist use ~/.config/midiplusplus/config.json. Before first launch, place a copy of a Windows config.json beside the Linux executable for automatic import, or copy it into the XDG config directory while the app is closed. Existing settings take precedence. Select Linux paths for former Windows playlist entries. Customize note mappings, sustain key and local hotkeys in the JSON. The default input mapping uses US physical key positions.

The Linux interface exposes keyboard output, asynchronous song loading, transport, track controls, ALSA live input and transposition. The Windows kernel-streaming, WinMM wait strategy, and typed-layout mappings do not select Linux backends. Auto transpose analyzes the mapped notes and uses the configured piano transpose keys at playback start to compensate for the note shift. Start the piano at zero transpose. Use Bind shortcuts on desktops that advertise the GlobalShortcuts portal. COSMIC uses compositor-configured shortcuts. Other compositors currently use manual focus mode. The original project documentation is under docs/UPSTREAM-README.md.

## Update or uninstall

Stop playback and quit the running application before replacing it. To update the Debian installation, run `sudo apt install ./midiplusplus-linux_1.0.6+linux.2-1_amd64.deb`. This version sorts after 1.0.6+linux.1-1. To uninstall, use `sudo apt remove midiplusplus-linux`.

To update an AppImage, download or copy the new file, verify its checksum, mark it executable, and update any desktop shortcut that uses its path. To uninstall it, delete the AppImage you installed. Remove your custom MIDI++ compositor shortcuts if you retire either installation.

Both formats use the same per-user settings. Keep a backup of the XDG configuration directory before an upgrade. Package removal preserves personal MIDI files, settings, playlist and logs. Logs normally live under ~/.local/state/midiplusplus/logs. If you installed an optional udev rule solely for MIDI++, remove that rule and reload the udev rules as described in BUILD.md.

## Build, license and verification

[Build and device access](BUILD.md) · [Tests](TESTING.md) · [Troubleshooting](TROUBLESHOOTING.md) · [Benchmark results](benchmarks/RESULTS.md) · [Changes](CHANGELOG.md) · [Porting audit](PORTING_PLAN.md)

GPL version 3. Original MIDI++ by Zephkek and contributors. Protocol and dependency notices accompany the source and packages. Distribute the matching source and build materials alongside the binaries. [Upstream v1.0.6](https://github.com/Zephkek/MIDIPlusPlus/releases/tag/v1.0.6)

Extended supervised Keys acceptance for v1.0.6-linux.1 passed on COSMIC/Wayland with Sober on December 4. Run `midiplusplus --diagnostic-long` to load the 50-second score. [Acceptance coverage and passage timings](TESTING.md)

Use `midiplusplus --capabilities` to inspect this session's focus protocol, Sober window, shortcut portal and uinput permission. Use `midiplusplus --control status` to read JSON from a running instance, including scheduled notes, kernel-submitted key edges and device write failures.
