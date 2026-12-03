# Native Linux measurements

## v1.0.6-linux.1 release run · December 4, 2026

Pop!_OS 26.04 x86-64, Ryzen 5 5600 (6 cores, 12 threads), 31 GiB usable RAM, GeForce RTX 3060 Ti, GCC 15.2, Qt 6.10.2. CMake Release used `-O3 -DNDEBUG` and ordinary thread scheduling. Each row is one fresh process reading a freshly generated, cached SMF 0 file. Counts exclude the end-of-track marker. Each note has one note-on and one note-off.

| Channel events | Notes | Parse (ms) | Prepare (ms) | Total load (ms) | Peak RSS (KiB) | Process CPU |
|---:|---:|---:|---:|---:|---:|---:|
| 1,000 | 500 | 0.061 | 0.008 | 0.079 | 4,712 | 100% |
| 10,000 | 5,000 | 0.235 | 0.054 | 0.299 | 4,984 | 0% |
| 100,000 | 50,000 | 2.326 | 0.728 | 3.061 | 6,308 | 100% |
| 1,000,000 | 500,000 | 21.681 | 6.848 | 28.541 | 23,604 | 96% |
| 5,000,000 | 2,500,000 | 99.948 | 8.749 | 108.708 | 81,868 | 100% |

Total load includes file I/O, parsing, merging, tempo conversion and preparation. At five million events this was 46.0 million channel events/s. Above four million events the upstream engine omits its duration table. The short-process CPU figures reflect the resolution of GNU time.

At 100 notes/s for five seconds the recorder observed all 500 strikes. Lateness relative to the expected press deadline was 0.058 ms median, 0.061 ms p95 and 0.066 ms maximum. The last error minus the first was −0.0014 ms. Pause to all keys up took 0.077 ms. Cancelling dispatch of a million events queued for one timestamp took 0.036 ms and the recorder saw the key released. During the five-million-event load the offscreen GUI answered 87 IPC queries with a median round trip of 0.109 ms, p95 of 0.183 ms and maximum of 28.092 ms including startup.

Reproduce the measurements from a Release build with the following commands.

```sh
python3 benchmarks/fixtures.py build/fixtures
for n in 1000 10000 100000 1000000 5000000; do
  /usr/bin/time -f '%M KiB %P CPU' build/engine-test "build/fixtures/$n.mid"
done
build/timing-bench
build/transport-test
python3 benchmarks/gui.py "$PWD/build/midiplusplus" "$PWD/build/fixtures/5000000.mid"
```

The timing and cancellation measurements end at the recorder. Compositor latency, game registration, long-duration in-game drift, and comparative Windows throughput have no numerical baseline here. The earlier checkpoint below describes the source comparison.

## Previous checkpoint · December 3, 2026

Pop!_OS 26.04, Ryzen 5 5600, 31 GiB usable RAM, GCC 15.2, CMake Release (-O3 -DNDEBUG). One run per size, newly generated files in the filesystem cache. Generate with `python3 benchmarks/fixtures.py build/fixtures`, then time each file independently with `/usr/bin/time -f '%M %P' build/engine-test FILE`. Counts exclude the end-of-track meta event. Each note produces two channel events.

| Channel events | Note-ons | Load and prepare (ms) | Peak RSS (KiB) | Process CPU |
|---:|---:|---:|---:|---:|
|1,000|500|0.078|4,760|100%|
|10,000|5,000|0.372|4,808|50%|
|100,000|50,000|2.981|6,448|100%|
|1,000,000|500,000|29.849|23,672|100%|
|5,000,000|2,500,000|103.471|81,872|99%|

Loading includes file I/O, track merging, tempo conversion and preparation. At five million events throughput was 48.3 million channel events/s. Upstream skips the duration table above four million events. This saves memory and limits the restoration of held notes on seeking. CPU percentages for short processes have low resolution.

`build/timing-bench` played 500 alternating note-on/off pairs at 100 notes/s for five seconds, observing the keyboard sink against steady-clock deadlines. All 500 presses arrived. Median lateness was 0.0649 ms, p95 0.0761 ms, maximum 0.4287 ms. Difference between last and first scheduling error was +0.0005 ms. Pause to observed release was 0.0777 ms with 20 µs polling. No Windows binary, real uinput delivery or in-game registration benchmark was run. Absolute scheduling, event order, adaptive batching and duration cutoff were compared against the tagged source. Windows timing, sustained GUI frame latency and dense in-game note loss remain unmeasured.

A second run instrumented the parse/prepare boundary. Parsing includes byte loading, track merge and tempo conversion. Preparation includes releasing the input buffer, duration pairing, pedal indices, density analysis and track metadata.

| Events | Parse (ms) | Prepare (ms) |
|---:|---:|---:|
|1,000|0.073|0.007|
|10,000|0.259|0.060|
|100,000|2.025|0.614|
|1,000,000|21.768|6.286|
|5,000,000|102.429|8.838|

The dense cancellation test queues one million channel events at a single timestamp with a recorder and requests shutdown after observing the first strike. Shutdown took 0.039 ms in one Release run and all keys were up. The offscreen GUI answered 89 status queries during a five-million-event load, measured with benchmarks/gui.py. Median socket round trip was 0.110 ms, p95 was 0.163 ms and maximum was 29.162 ms including the first request during startup. These results measure control responsiveness with a single-track fixture. Graphics hardware on the test system was a GeForce RTX 3060 Ti (8192 MiB).
