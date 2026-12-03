"""Start an isolated desktop instance. Commands exercise IPC without arming input."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

binary, fixture = map(Path, sys.argv[1:])
with tempfile.TemporaryDirectory() as temp:
    env = dict(os.environ, XDG_CONFIG_HOME=temp, XDG_STATE_HOME=temp,
               XDG_RUNTIME_DIR=temp, QT_QPA_PLATFORM='offscreen', WAYLAND_DISPLAY='missing-test-display')
    process = subprocess.Popen([binary, fixture], env=env)
    try:
        for _ in range(200):
            if (Path(temp)/'midiplusplus.sock').is_socket():
                break
            if process.poll() is not None:
                raise RuntimeError('GUI exited during startup')
            time.sleep(.01)
        for control in ['seek-forward','seek-backward','stop','panic']:
            subprocess.run([binary,'--control',control], env=env,check=True,timeout=4)
        time.sleep(.1)
        process.terminate()
        assert process.wait(5)==0
        config = json.loads((Path(temp)/'midiplusplus/config.json').read_text())
        assert str(fixture) in config['PLAYLIST_FILES']
        assert '14 notes' in (Path(temp)/'midiplusplus/logs/player.log').read_text() or ' BPM ' in (Path(temp)/'midiplusplus/logs/player.log').read_text()
    finally:
        if process.poll() is None:
            process.kill()
            process.wait()
