# Contributing

Open a bug report or feature request in this fork's issue tracker. For a compatibility report, include the distribution and version, CPU architecture, desktop, session type (Wayland or X11), MIDI++ version, installation method, output mode and target piano or receiver. For hardware tests also include the controller model, channel, pedal behavior and what happened on unplug. Separate observations from expected behavior.

Try the bundled diagnostic before sharing a score. Provide the smallest reproducible steps and relevant log excerpts after removing names, home paths, library contents and device identifiers. The usual log is `~/.local/state/midiplusplus/logs/player.log`. Check permissions before sharing third-party MIDI files. See [security reporting](SECURITY.md) for sensitive findings.

For a pull request, branch from the current default branch, keep the change focused and describe how you tested it. Run the [native build and tests](BUILD.md) and document any skipped integration checks. Playback changes benefit from recorder tests and paired [benchmarks](benchmarks/RESULTS.md). Preserve upstream notices and identify the source and license of third-party material. Contributions to the application are distributed under its GPL-3.0 license.
