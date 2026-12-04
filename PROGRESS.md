# Release status

| Release | Implementation | Validation |
|---|---|---|
| v1.0.6-linux.1 | `0f3801a` | Original native Linux release. Extended Keys acceptance on COSMIC/Wayland and Sober passed. |
| v1.0.6-linux.2 | `e13fe47` | File and live MidiConnect, persistent appearance selection and expanded controller. Release files verified against the original package manifests. |

The maintainer completed Linux.2 manual acceptance on Pop!_OS 26.04 LTS with Sober. Standard and dense scores, both output modes, in-game MidiConnect reception, panic after focus loss, transport, speed, window-switch pause, stuck-note prevention and all appearance modes passed. Quantitative game-side timing, physical MIDI hardware, other receiver versions and other desktops remain open.

Nine automated cases passed with GCC Release, Clang Debug, ASan/UBSan and TSan. The sequencer test used a virtual MIDI source. A fresh Release build from the corresponding source archive matched the Debian and AppImage executable bytes and passed all nine tests. The paired benchmark recorded 114.0 ms median load time for five million MIDI events, 80.0 MiB median peak RSS and 0.0606 ms median run p95 internal scheduling lateness.

Release tags identify the source used by each asset set. Later documentation on the default branch records the manual acceptance report. [Test coverage](TESTING.md) · [Measurements and fixtures](benchmarks/RESULTS.md) · [Porting audit](PORTING_PLAN.md)
