"""Measure control round-trip latency during an asynchronous load, without arming playback."""
import json
import os
import pathlib
import socket
import statistics
import subprocess
import sys
import tempfile
import time

with tempfile.TemporaryDirectory() as temp:
    env = dict(os.environ, XDG_RUNTIME_DIR=temp, XDG_CONFIG_HOME=temp, XDG_STATE_HOME=temp,
               QT_QPA_PLATFORM='offscreen', WAYLAND_DISPLAY='unused-benchmark-display')
    binary, song = sys.argv[1:]
    process = subprocess.Popen([binary,song], env=env, stderr=subprocess.DEVNULL)
    path = str(pathlib.Path(temp)/'midiplusplus.sock')
    try:
        deadline = time.monotonic()+10
        while not os.path.exists(path) and time.monotonic()<deadline:
            time.sleep(.001)
        latency = []
        while time.monotonic()<deadline:
            start = time.monotonic_ns()
            with socket.socket(socket.AF_UNIX) as client:
                client.settimeout(3)
                client.connect(path)
                client.sendall(b'status\n')
                with client.makefile('rb') as stream:
                    result = json.loads(stream.readline())
            elapsed = (time.monotonic_ns()-start)/1e6
            if result['events']:
                break
            latency.append(elapsed)
            time.sleep(.001)
        else:
            raise RuntimeError('song load timeout')
        print(f"{result['events']} events, {len(latency)} samples, median {statistics.median(latency):.3f} ms, "
              f"p95 {sorted(latency)[int(.95*len(latency))]:.3f} ms, max {max(latency):.3f} ms")
    finally:
        process.terminate()
        process.wait(5)
