#!/usr/bin/env python3
"""Build original PS4-inspired MyShell personalization assets, offline."""
import argparse
import io
import math
import struct
import wave
import zipfile
import zlib
from pathlib import Path
from array import array
import sys

RATE = 44100
W, H = 960, 544
TAU = math.tau


def wav(seconds, sample):
    n = round(seconds * RATE)
    pcm = array('h')
    for i in range(n):
        l, r = sample(i, n)
        pcm.extend(round(max(-1, min(1, v)) * 32767) for v in (l, r))
    if sys.byteorder != 'little':
        pcm.byteswap()
    out = io.BytesIO()
    with wave.open(out, 'wb') as f:
        f.setparams((2, 2, RATE, n, 'NONE', 'not compressed'))
        f.writeframes(pcm.tobytes())
    return out.getvalue()


def ambient():
    # Original non-melodic ambient pad, periodic oscillator phases.
    seconds = 24
    notes = [55, 82.5, 110, 130.8128, 164.8138, 196, 220, 261.6256]
    cycles = [round(f * seconds) for f in notes]
    def sample(i, n):
        p = TAU * i / n
        l = r = 0.0
        for k, c in enumerate(cycles):
            env = (0.57 + 0.30 * math.sin(p * (1 + k % 3) + k * 1.3))
            a = (0.037 if k < 3 else 0.019) * env
            phase = p * c + 0.18 * math.sin(p * 2 + k)
            v = a * (math.sin(phase) + 0.17 * math.sin(2 * phase))
            l += v * (0.82 + 0.15 * math.sin(k * 2.1))
            r += v * (0.82 - 0.15 * math.sin(k * 2.1))
        return l, r
    return wav(seconds, sample)


def effect(seconds, freqs):
    def sample(i, n):
        t = i / RATE
        env = min(1, t / .009, (n - 1 - i) / (RATE * .025)) * math.exp(-t * 17)
        v = .19 * env * sum(math.sin(TAU * f * t) for f in freqs) / len(freqs)
        return v, v
    return wav(seconds, sample)


def wallpaper():
    raw = bytearray()
    for y in range(H):
        raw.append(0)
        v = y / (H - 1)
        for x in range(W):
            u = x / (W - 1)
            glow = math.exp(-((u-.53)**2/.26 + (v-.58)**2/.17))
            wave_y = .70 + .12*math.sin(u*5.5+.5) + .045*math.sin(u*11.4)
            wave2 = .81 + .09*math.sin(u*5.4+1.8)
            ribbon = math.exp(-((v-wave_y)/.028)**2)*.65 + math.exp(-((v-wave2)/.055)**2)*.32
            edge = math.exp(-((v-wave_y+.022)/.004)**2)*.28
            raw.extend((int(min(255, 3+12*glow+35*ribbon+55*edge)), int(min(255, 18+70*glow+65*ribbon+80*edge)), int(min(255, 57+110*glow+57*ribbon+50*edge))))
    def chunk(name, data):
        return struct.pack('>I', len(data)) + name + data + struct.pack('>I', zlib.crc32(name+data)&0xffffffff)
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',W,H,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b'')


GUIDE = '''MyShell PS4-inspired companion pack (unofficial)
Requires the original MyShell v1.4.0. No VPK, game, Sony asset or plugin is included.
1. Back up ux0:/data/MyShell/ and keep your existing launcher installed.
2. Extract the ZIP on your computer. Copy only copy-to-ux0/data/MyShell/music/Orbis Ambient.wav into ux0:/data/MyShell/music/ (do not overwrite without a backup).
3. In MyShell Settings choose the existing PS4-inspired anniversary theme if available, Classic layout, CRT off and a carousel limit of 6 or 10 if available.
4. In Media > Music play Orbis Ambient. SELECT opens the quick player while music plays. Enable repeat if your build offers it. Auto-start and repeat behavior are not verified.
5. Optional: copy extras/blue-waves.png into ux0:/data/MyShell/backgrounds/ using the exact TITLE_ID.png filename of a game, and choose custom background for that game. This is not a global theme installer. Back up any file with the same name.
6. extras/sfx/*.wav are original reference assets ONLY. The stock launcher does not have a documented way to bind them to navigation events. Do not copy them to the music directory.
To revert, remove only the files you added and restore any overwritten backups. Restore your prior theme in Settings.
Original music and art, not Sony recordings or artwork. No Vita hardware test has been performed.
'''


def build(path):
    files = {'copy-to-ux0/data/MyShell/music/Orbis Ambient.wav': ambient(), 'extras/blue-waves.png': wallpaper(), 'INSTALL.txt': GUIDE.encode()}
    for name, duration, freqs in [('move',.12,(760,1130)),('confirm',.23,(660,990,1320)),('back',.18,(440,660)),('error',.22,(190,245)),('open',.28,(330,495,740))]:
        files['extras/sfx/'+name+'.wav'] = effect(duration,freqs)
    path.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(path, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        for name, data in files.items():
            entry = zipfile.ZipInfo(name, (2026,1,1,0,0,0))
            entry.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(entry, data)
    with zipfile.ZipFile(path) as z:
        assert z.testzip() is None
        for name in z.namelist():
            if name.endswith('.wav'):
                with wave.open(io.BytesIO(z.read(name))) as f:
                    assert (f.getnchannels(), f.getsampwidth(), f.getframerate()) == (2,2,RATE)
                    assert f.getnframes() > 0
            elif name.endswith('.png'):
                assert struct.unpack('>II', z.read(name)[16:24]) == (W,H)
    print(path)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=Path('dist/MyShell-PS4-companion.zip'))
    build(parser.parse_args().output)
