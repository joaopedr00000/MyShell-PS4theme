#!/usr/bin/env python3
"""Package user-supplied audio locally; no network access."""
import argparse, hashlib, json, zipfile
from pathlib import Path
FILES = {'main': ('01 Main.mp3','copy-to-ux0/data/MyShell/music/PS4 Main.mp3'), 'login': ('02 Login.mp3','native-reference/PS4 Login.mp3'), 'snd0': ('03 Sound.mp3','native-reference/PS4 snd0.mp3')}
def build(folder, output):
    output.parent.mkdir(parents=True, exist_ok=True)
    manifest = {}
    with zipfile.ZipFile(output,'w',zipfile.ZIP_DEFLATED) as z:
        for role,(name,target) in FILES.items():
            data=(folder/name).read_bytes()
            if not data or not (data.startswith(b'ID3') or data[0]==255):
                raise ValueError('Expected MP3: '+name)
            z.writestr(target,data)
            manifest[role]={'source':name,'target':target,'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()}
        z.writestr('INSTALL.txt','Back up ux0:/data/MyShell/. Copy PS4 Main.mp3 to ux0:/data/MyShell/music/ and play in Media > Music. Login and snd0 are reference-only; no documented stock bindings. Original bytes preserved. Do not redistribute without permission.\n')
        z.writestr('manifest.json',json.dumps(manifest,indent=2))
    with zipfile.ZipFile(output) as z:
        assert z.testzip() is None
        for v in manifest.values():
            assert hashlib.sha256(z.read(v['target'])).hexdigest()==v['sha256']
    print(output)
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('folder',type=Path)
    p.add_argument('--output',type=Path,default=Path('dist/MyShell-PS4-personal-audio.zip'))
    a=p.parse_args();build(a.folder,a.output)
