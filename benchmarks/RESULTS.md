# Native Linux measurements, 2026-12-03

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
