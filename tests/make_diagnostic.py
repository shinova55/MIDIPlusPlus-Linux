"""Rebuild the 50-second, format 1 supervised piano acceptance score."""
from pathlib import Path
import struct

PPQ = 480
SECTION = 16 * PPQ
tracks = [[] for _ in range(3)]

def event(track, tick, *data):
    tracks[track].append((tick, bytes(data)))

def meta(track, tick, kind, data):
    event(track, tick, 0xff, kind, len(data), *data)

def note(track, beat, pitch, duration, velocity=90):
    tick = round(beat * PPQ)
    channel = track - 1
    event(track, tick, 0x90 | channel, pitch, velocity)
    event(track, tick + round(duration * PPQ), 0x80 | channel, pitch, 0)

def varlen(value):
    data = [value & 127]
    value >>= 7
    while value:
        data.append(128 | (value & 127))
        value >>= 7
    return bytes(reversed(data))

def encode(events):
    data = bytearray()
    previous = 0
    for tick, message in sorted(events, key=lambda pair: pair[0]):
        data.extend(varlen(tick - previous))
        data.extend(message)
        previous = tick
    data.extend(varlen(6*SECTION - previous) + bytes([0xff, 0x2f, 0]))
    return b'MTrk' + struct.pack('>I', len(data)) + data

for index, title in enumerate(['Tempo and section markers','Melody','Chords and bass']):
    meta(index, 0, 3, title.encode())
meta(0, 0, 0x58, bytes([4, 2, 24, 8]))
sections = [('Single notes',120),('Chord progression',120),('Repeated notes',150),
            ('Pedal comparison',96),('Short and held notes',120),('Two-track finale',100)]
for i,(title,bpm) in enumerate(sections):
    tick=i*SECTION
    meta(0,tick,6,title.encode())
    meta(0,tick,0x51,round(60_000_000/bpm).to_bytes(3,'big'))

for i,pitch in enumerate([60,62,64,65,67,69,71,72,72,71,69,67,65,64,62,60]):
    note(1,i,pitch,.7)
for i,chord in enumerate([(60,64,67),(57,60,64),(53,57,60),(55,59,62)]):
    for pitch in chord:
        note(2,16+i*4,pitch,3)
for i in range(64):
    note(1,32+i/4,60 if i<32 else (61 if i%2 else 60),.125)
for half in range(2):
    start=48+8*half
    if half:
        event(2,start*PPQ,0xb1,64,127)
    for i,pitch in enumerate([48,55,60,64,67,64]):
        note(2,start+i,pitch,.4)
    event(2,(start+7)*PPQ,0xb1,64,0)
for i in range(4):
    base=64+i*4
    note(2,base,48+i,3.5)
    for offset,duration,pitch in [(0,.125,72),(.5,.375,71),(1,.75,69),(2,1.5,67)]:
        note(1,base+offset,pitch,duration)
for i in range(16):
    base=80+i
    note(1,base,[60,62,64,67,69,67,64,62][i%8],1 if i==15 else .5)
    if i%4==0:
        for pitch in [(48,55,60),(45,52,57),(53,57,60),(55,59,62)][i//4]:
            note(2,base,pitch,3.5)
path = Path(__file__).resolve().parents[1]/'resources/diagnostic-50s.mid'
path.write_bytes(b'MThd'+struct.pack('>IHHH',6,1,len(tracks),PPQ)+b''.join(map(encode,tracks)))
