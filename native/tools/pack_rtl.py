#!/usr/bin/env python3
"""Overlay rebuilt SELF and official plugin assets on the exact original VPK."""
import hashlib
import pathlib
import sys
import zipfile

base, build, plugins, output = map(pathlib.Path, sys.argv[1:])
def sha(data):
    return hashlib.sha256(data).hexdigest()
assert sha(base.read_bytes()) == "bdcae219d34bbd6b3a7a3027b501021c94876813830351a972922f75b46f94ec"
expected = {
    "return-to-launcher.suprx": "5e73a66efcbaef7779ea20eab240dce9792ac06afa2681b827dfb9b4e2d763df",
    "return-to-launcher-hide-livearea.skprx": "937208035939d735fe79130eaa5f90f5cb58ef4fb100f92f8c61c156f361e661",
}
overlay = {"eboot.bin": (build / "eboot.bin").read_bytes()}
for name, digest in expected.items():
    data = (plugins / name).read_bytes()
    assert data[:4] == b"SCE\x00" and 64 < len(data) < 524288, name
    expected[name] = sha(data)
    overlay["plugins/" + name] = data
for name, data in overlay.items():
    assert data[:4] == b"SCE\x00" and len(data) > 64, name
with zipfile.ZipFile(base) as z, zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED) as o:
    assert z.testzip() is None and len(z.namelist()) == len(set(z.namelist()))
    for info in z.infolist():
        if info.filename.lower().endswith((".suprx", ".skprx")):
            continue
        o.writestr(info, overlay.pop(info.filename, z.read(info.filename)))
    for name, data in overlay.items():
        o.writestr(name, data)
    o.writestr("metadata/store-ca.pem", (plugins / "store-ca.pem").read_bytes())
    o.writestr("plugins/ReturnToLauncher-LICENSE.txt", (plugins / "LICENSE").read_bytes())
with zipfile.ZipFile(base) as z, zipfile.ZipFile(output) as o:
    assert o.testzip() is None
    assert len(o.namelist()) == len(set(o.namelist()))
    for name in z.namelist():
        if name != "eboot.bin" and not name.lower().endswith((".suprx", ".skprx")):
            assert sha(z.read(name)) == sha(o.read(name)), name
    for name, digest in expected.items():
        assert sha(o.read("plugins/" + name)) == digest
    assert {x for x in o.namelist() if x.lower().endswith((".suprx", ".skprx"))} == {"plugins/" + x for x in expected}
    assert o.read("eboot.bin") == (build / "eboot.bin").read_bytes()
print("VPK verified; original assets unchanged; modified RTL pair digests verified.")
