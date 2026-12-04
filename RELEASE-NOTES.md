# MIDI++ v1.0.6-linux.2

Unofficial Linux release · December 4, 2026 · based on Zephkek MIDI++ v1.0.6

Select Keys or MidiConnect for file playback and ALSA input. MidiConnect carries pitch, release, velocity and sustain in the upstream keypad format. Stop, output changes and disconnects release tracked receiver state when delivery is available. The focus guard pauses output on focus loss. Return to the same receiver before rearming or invoking guarded panic to flush deferred note-offs. The status command reports encoder batch drops and uinput write failures.

Qt offers System, Light and Dark appearance with persistent settings and a palette fallback for platforms that ignore explicit color-scheme hints. Local controllers can list and select songs, read time and speed, seek precisely and change speed through the same-user Unix socket. Existing shortcuts remain available.

Install the Debian package or use the x86-64 AppImage on a compatible Linux system. The build requires Qt 6.8 or later. Both packages include the diagnostic scores. README.md covers setup, upgrade and control syntax.

On the Ryzen 5 5600, five million synthetic MIDI events loaded in 114.0 ms median at about 80 MiB RSS. The 100 notes/s recorder observed all 500 strikes in each run with a median run p95 of 0.0606 ms. See benchmarks/RESULTS.md for paired measurements against Linux.1.

Automated protocol checks exercise a mock receiver. In-game MidiConnect reception, Num Lock behavior, and physical USB keyboards await supervised acceptance. The historical Linux.1 Sober acceptance covers ordinary Keys output. MidiConnect has a 48-onset dispatch cap and provides no acknowledgement from the receiver. CC66 emulation is available in Keys mode.
