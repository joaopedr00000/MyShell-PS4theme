#!/usr/bin/env python3
"""Convert private user-supplied tracks to VitaOrbis streaming PCM."""
import argparse, subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument("input", type=Path)
p.add_argument("--output", type=Path, default=Path("VitaOrbis/audio"))
a=p.parse_args()
a.output.mkdir(parents=True,exist_ok=True)
for source,target in [("01 Main.mp3","main.pcm"),("02 Login.mp3","login.pcm")]:
    subprocess.run(["ffmpeg","-nostdin","-n","-i",str(a.input/source),"-f","s16le","-ar","48000","-ac","2",str(a.output/target)],check=True)
print("Copy the audio folder to ux0:/data/VitaOrbis/. Original MP3s remain unchanged.")
