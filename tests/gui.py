"""Start an isolated desktop instance. Commands exercise IPC without arming input."""
import json
import os
from pathlib import Path
import socket
import shutil
import subprocess
import sys
import tempfile
import time

binary, fixture = map(Path, sys.argv[1:])
with tempfile.TemporaryDirectory() as temp:
    env = dict(os.environ, XDG_CONFIG_HOME=temp, XDG_STATE_HOME=temp,
               XDG_RUNTIME_DIR=temp, QT_QPA_PLATFORM='offscreen', WAYLAND_DISPLAY='missing-test-display')
    second = Path(temp) / 'two "tracks".midi'
    shutil.copyfile(fixture, second)
    process = subprocess.Popen([binary, fixture, second], env=env)
    try:
        for _ in range(200):
            if (Path(temp)/'midiplusplus.sock').is_socket():
                break
            if process.poll() is not None:
                raise RuntimeError('GUI exited during startup')
            time.sleep(.01)
        for control in ['seek-forward','seek-backward','stop','panic']:
            subprocess.run([binary,'--control',control], env=env,check=True,timeout=4)
        def call(*args, valid=True):
            r = subprocess.run([binary, '--control', *args], env=env, capture_output=True, timeout=5)
            assert r.returncode == (0 if valid else 2), (args, r)
            return json.loads(r.stdout) if r.stdout else None
        listing = call('list-songs')['songs']
        assert [item['path'] for item in listing] == [str(fixture), str(second)]
        def loaded(path):
            for _ in range(100):
                song = call('current-song')['song']
                if song and song['path'] == str(path):
                    return
                time.sleep(.01)
            raise RuntimeError(f'load timeout: {path}')
        loaded(fixture)
        assert call('duration')['duration_ns'] > 1000000
        call('seek-ns', '1000000')
        assert call('position')['position_ns'] == 1000000
        call('set-speed', '1.25')
        assert call('speed')['speed'] == 1.25
        assert call('output-mode')['output_mode'] == 'Keys'
        call('select-song', listing[1]['id'])
        loaded(second)
        call('next', valid=False)
        call('previous')
        loaded(fixture)
        call('next')
        loaded(second)
        for args in [('set-speed','nan'), ('set-speed','5'), ('set-speed','1e0'),
                     ('seek-ns','-1'), ('seek-ns','99999999999999999999'), ('select-song','unknown')]:
            call(*args, valid=False)
        endpoint = Path(temp) / 'midiplusplus.sock'
        assert endpoint.stat().st_mode & 0o077 == 0
        with socket.socket(socket.AF_UNIX) as client:
            client.settimeout(3)
            client.connect(str(endpoint))
            client.sendall(b'x'*128)
            assert client.recv(64) == b'invalid\n'
        call('panic')
        assert call('status')['playing'] is False
        process.terminate()
        assert process.wait(5)==0
        config = json.loads((Path(temp)/'midiplusplus/config.json').read_text())
        assert str(fixture) in config['PLAYLIST_FILES']
        assert '14 notes' in (Path(temp)/'midiplusplus/logs/player.log').read_text() or ' BPM ' in (Path(temp)/'midiplusplus/logs/player.log').read_text()
    finally:
        if process.poll() is None:
            process.kill()
            process.wait()
