"""Generate deterministic SMF 0 fixtures with N channel events plus end-of-track."""
import pathlib
import struct
import sys

destination = pathlib.Path(sys.argv[1])
destination.mkdir(parents=True, exist_ok=True)
for count in (1000, 10000, 100000, 1000000, 5000000):
    pair = bytes([0, 0x90, 60, 96, 1, 0x80, 60, 0])
    track = pair * (count // 2) + bytes([0, 255, 47, 0])
    header = b'MThd' + struct.pack('>IHHH', 6, 0, 1, 480)
    (destination / f'{count}.mid').write_bytes(header + b'MTrk' + struct.pack('>I', len(track)) + track)
