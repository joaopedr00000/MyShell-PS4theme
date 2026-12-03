# VitaOrbis native alpha (00.01)

Standalone native C/VitaSDK implementation, not a modified MyShell binary. Title ID ORBS00001, independent data directory ux0:/data/VitaOrbis/. No plugin, system replacement or automatic boot. MyShell source is unavailable in the public fork.

Build with VitaSDK (including libvita2d) using `cmake -S native -B build && cmake --build build`. The GitHub Actions workflow builds an unsigned-homebrew VPK artifact, not a public release. Install on a homebrew-enabled Vita using VitaShell only after successful compilation. No hardware test has been performed.

Initial implementation: procedural blue waves, profile selection (visual only), horizontal installed-title carousel, upper function row, information view, library, controller/analog navigation, local SFO titles and icon cache, AppMgr launch request, separate login/home background audio thread, simple original synthesized button sounds. The titles are scanned from ux0:app only, with a limit of 512. The system clock, battery and launch requests need on-device validation. UI and wave animation are approximations; there is no touch UI yet, dynamic artwork, authentic PS4 SFX bank, PSN, PSP/PS1 direct launch, persistent profiles, automatic return, or guaranteed 60 FPS.

Audio: run `python3 native/tools/prepare_audio.py /path/to/private/mp3s` (requires ffmpeg), then copy the generated audio folder to ux0:/data/VitaOrbis/audio/. PCM is 48 kHz stereo s16le and consumes roughly 97 MB for the supplied login and main files together. The original MP3 files are unchanged and not included in the VPK or GitHub. 03 Sound.mp3 is not a mapped event bank and is not used. The default synthetic effects are placeholders. Audio loops from start to EOF; exact original loop points are not established. SELECT toggles audio. This is a standalone prototype, and the prior browser preview remains available for design comparison only.


## Audio update 00.02
The provided PCM files are still separate, not bundled publicly. Copy the `VitaOrbis` directory from the private audio pack into `ux0:/data/`. The launcher now tries the BGM audio port and falls back to MAIN, explicitly sets channel volume, reports missing files and audio errors, and writes `ux0:/data/VitaOrbis/audio.log` (overwritten at startup). It also accepts optional app0:/audio PCM files if privately packaged. SELECT toggles music and provisional effects. Original per-event PS4 sound effects are not yet mapped. No on-device audio test has been performed.
