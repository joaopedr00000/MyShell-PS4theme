#!/usr/bin/env python3
"""Repack VitaOrbis with an authorized local sound ZIP, preserving all other files."""
import argparse
from pathlib import Path
import zipfile

SOUNDS = ["audio/main.ogg", "audio/login.ogg"] + [
    f"audio/sfx/{i:02d}.pcm" for i in range(1, 12)
] + ["extras/error.ogg", "extras/startup.ogg"]

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("vpk", "sounds", "output"):
        parser.add_argument(arg, type=Path)
    a = parser.parse_args()
    if a.output.exists() or a.output.resolve() in (a.vpk.resolve(), a.sounds.resolve()):
        parser.error("Choose a new output file.")
    with zipfile.ZipFile(a.vpk) as src, zipfile.ZipFile(a.sounds) as pack:
        if src.testzip() or pack.testzip():
            parser.error("Input archive failed CRC check.")
        if len(set(src.namelist())) != len(src.namelist()):
            parser.error("Duplicate input VPK paths.")
        if not {"eboot.bin", "sce_sys/param.sfo"}.issubset(src.namelist()):
            parser.error("Invalid VPK.")
        if set(pack.namelist()) != set(SOUNDS) or len(pack.namelist()) != len(SOUNDS):
            parser.error("Expected exactly the 15 sound files.")
        audio = {n: pack.read(n) for n in SOUNDS}
        for n, data in audio.items():
            if not data or (n.endswith(".pcm") and len(data) % 2) or (n.endswith(".ogg") and not data.startswith(b"OggS")):
                parser.error(f"Invalid audio: {n}")
        a.output.parent.mkdir(parents=True, exist_ok=True)
        with zipfile.ZipFile(a.output, "x", zipfile.ZIP_DEFLATED) as dst:
            for entry in src.infolist():
                if entry.filename not in audio:
                    dst.writestr(entry, src.read(entry))
            for n, data in audio.items():
                dst.writestr(n, data)
        with zipfile.ZipFile(a.output) as dst:
            if dst.testzip() or any(dst.read(n) != data for n, data in audio.items()) or any(dst.read(n) != src.read(n) for n in src.namelist() if n not in audio):
                raise RuntimeError("Output verification failed.")
    print(f"Verified: {a.output} ({len(SOUNDS)} sounds)")

if __name__ == "__main__":
    main()
