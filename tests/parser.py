import pathlib
import struct
import subprocess
import sys
import tempfile

exe = sys.argv[1]
def smf(tracks, division=96):
    head = b'MThd' + struct.pack('>IHHH', 6, int(len(tracks)>1), len(tracks), division)
    return head + b''.join(b'MTrk'+struct.pack('>I',len(t))+t for t in tracks)

with tempfile.TemporaryDirectory() as temp:
    path = pathlib.Path(temp) / 'test.midi'
    def check(data, expected):
        path.write_bytes(data)
        result = subprocess.run([exe,path],capture_output=True,text=True,timeout=5)
        if expected is None:
            assert result.returncode == 1, result
        else:
            assert result.returncode == 0 and result.stdout.startswith(expected), result
    check(b'',None)
    check(b'MThd'+bytes([255])*10,None)
    check(smf([b''],0),None)
    # A slow tempo and long delta would overflow a nanosecond deadline at 0.1x.
    check(smf([bytes.fromhex('00 ff 51 03 ff ff ff 99 80 80 00 90 3c 60')],1),None)
    check(smf([bytes.fromhex('00 90 3c')]),'0 events, 0 note-ons')
    check(smf([bytes.fromhex('00 ff 51 03 07 a1 20 81 00 ff 51 03 03 d0 90'),
               bytes.fromhex('00 90 3c 60 00 3c 40 81 00 3c 00 00 80 3c 00 00 b0 42 7f 01 42 00')]),
          '6 events, 2 note-ons')
    check(smf([bytes.fromhex('00 90 3c 60 60 3c 00')],0xe728),'2 events, 1 note-ons')
