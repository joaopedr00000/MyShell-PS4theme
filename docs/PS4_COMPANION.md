# MyShell PS4 theme — companion pack (experimental)

This fork is a companion to ALVA-Store's MyShell v1.4.0, not a rebuilt launcher. The public fork and upstream trees contain documentation only. No C/C++ source, theme loader specification or event-audio interface is present. No upstream binary is redistributed or modified. 

## Build and install
Run `python3 tools/build_pack.py` (Python 3.8+, standard library only). The output is `dist/MyShell-PS4-companion.zip`. The script checks ZIP integrity, WAV headers and PNG dimensions. Extract it on a computer and follow INSTALL.txt. The music player accepts PCM 44.1 kHz stereo 16-bit WAV; background playback is experimental. Use the built-in PS4 anniversary theme, Classic carousel, CRT off, and an appropriate tile limit if these settings are available. The generated background is optional **per-game** artwork, not an installable global theme. No undocumented config files are written.

## Design reference and native integration backlog
The target is the original PS4 blue home screen, not PS5's tabs or the later anniversary overlay. 
- Three vertical navigation regions: top function row, horizontal content row, content details below. Up/down moves between regions; left/right scrolls the active row. Keep touch and physical buttons.
- Native 960x544 layout target: top row y=30–110, content row y=135–315 with selected tile around 150 px and others around 116 px, details below. These are proposed dimensions, not measured PS4 values.
- Use original blue gradient and layered wave motion, translucent selection border, square covers, uncluttered text, independent transitions (120–220 ms), and reduced-motion toggle.
- Native audio integration requires actual source: preload the five small PCM clips, route move/confirm/back/error/open events, suppress repeat spam, provide independent music/SFX volumes and mute, and start a loop on entering home if enabled. Suspend on application launch, avoid blocking decode on render thread, release resources cleanly. The original 24 s ambient track is mathematically periodic; actual player gapless repeat is unverified. The reference effects in extras/sfx are not automatically played by stock MyShell.
- Preserve upstream library, PSP launcher, artwork caching, settings and accessibility. If rebuilding the app, reserve a unique Title ID and separate data folder; do not overwrite the original or install an automatic-start plugin until hardware tests pass.
- Hardware acceptance: test OLED and LCD Vita, verify library launch, 60 Hz frame pacing under load, no audio stutter, clean return from game, sleep/resume, and settings persistence. Test memory with 6/10 tiles and larger libraries. No console tests have been performed.

## Sources
- Official PS4 user guide: https://manuals.playstation.net/document/en/ps4/
- Upstream release: https://github.com/ALVA-Store/MyShell/releases/tag/v1.4.0
- MyShell user guide and anniversary themes: https://www.gamebrew.org/wiki/MyShell_Vita
- Local upstream music format: [MUSIC_V1_1_EN.md](MUSIC_V1_1_EN.md)

## Assets and attribution
The procedural music, sound effects and wave image are newly generated, not recordings or copied artwork from Sony. To use personally obtained audio, place compatible files in the documented music folder. Redistribution of proprietary audio requires appropriate rights. Credits and notices from upstream remain intact. No release or VPK has been published by this change.
