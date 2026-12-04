# Local controller reference

Start the GUI first. Run `midiplusplus --control COMMAND [ARG]` from the same desktop session. AppImage users can substitute the path to the running AppImage. Queries print one JSON object. Successful changes print `ok`. Invalid requests exit with status 2.

| Command | Meaning |
|---|---|
| `status` | Read transport, output, focus and cumulative dispatch counters. |
| `current-song` | Read the loaded song ID and absolute path, or null. |
| `list-songs` | Read the playlist as an array named `songs`. Each entry has an ID and path. |
| `select-song ID` | Select an ID returned by the list. Loading is asynchronous. Poll `current-song` until it matches. |
| `previous`, `next` | Load the adjacent playlist entry. The end of the list is a boundary. |
| `duration`, `position` | Read integer nanoseconds in `duration_ns` or `position_ns`. |
| `seek-ns N` | Seek to an integer number of nanoseconds between zero and the song duration. |
| `speed`, `set-speed RATE` | Read or change the playback rate, 0.10 through 4.00, up to two decimal places. |
| `output-mode` | Read `Keys` or `MidiConnect` in `output_mode`. Change output in the GUI. |
| `play-pause` | Start, pause, resume or cancel the countdown. The GUI focus guard applies. |
| `seek-backward`, `seek-forward` | Move by ten seconds. |
| `stop`, `panic` | Cancel arming, stop file and live output, release held state and rewind. Return to the same focused receiver to flush any pending MidiConnect releases. |

The endpoint is `$XDG_RUNTIME_DIR/midiplusplus.sock`. The server checks ownership and permissions of the directory, requests a user-only socket and checks the connecting process's effective user ID. Any process running as that user can issue commands. Song queries contain local paths. Remove personal details before sharing diagnostic output.
