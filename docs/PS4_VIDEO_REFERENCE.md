# PS4 reference video and supplied audio
Reference: https://www.youtube.com/watch?v=kqbkfi2wK3g — Looking at PS4 Menu 1 Day Before PS5 Comes Out. User-supplied local 1920×1080 recording, duration 602.77 s. Sampled 23 frames across the video. No third-party media committed.

| Time | Observed UI |
|---|---|
| 00:10 | Welcome screen, dark blue gradient and ribbon |
| 00:20 | Profile chooser: square tiles, outlined active selection |
| 01:30 | Home: small function row, enlarged selected tile with outlined border and title beside/below |
| 02:30 | Messages: thin separators and translucent blue panels |
| 04:00 | Avatar selection grid |
| 05:00 | Settings: outlined full-width selected row |
| 05:30 | Function focus: upper row moves down and content row shifts towards bottom |
| 07:30 | Selected game artwork behind content |
| 09:00 | Library tile with Start action |
| 09:30 | Library transition |

## Local audio
| Source | Embedded title | Duration | Format |
|---|---|---|---|
| 01 Main.mp3 | bgm_main | 386.87 s | MP3 stereo 44.1 kHz |
| 02 Login.mp3 | bgm_login | 117.97 s | MP3 stereo 44.1 kHz |
| 03 Sound.mp3 | snd0 | 137.33 s | MP3 stereo 44.1 kHz |

The first two have repeated passages (approximately 187.71 and 47.23 s respectively); exact loop boundaries remain unverified. The third is a continuous recording, not a documented event sample bank; do not arbitrarily assign its excerpts to UI navigation. Use original byte-identical files; do not normalize or trim. Stock MyShell supports manually playing the main MP3 in its music player; startup, separate login BGM and per-event playback require source changes. Original files remain local; rights to redistribute not established.

Run `python3 tools/import_reference_audio.py /path/to/local/audio` to generate a private ZIP. The script checks SHA-256 preservation and archive integrity. Do not publish generated ZIP unless authorized.

## Browser prototype
Open [preview/index.html](../preview/index.html) locally. It approximates the reference with animated procedural blue ribbons, distinct login/home/function/details modes, scrolling square tiles, outlines, translucent panels and keyboard/touch navigation. Select local MP3 files to hear the respective login and home tracks; no media is transmitted. This is an interface experiment, **not a Vita VPK**. Icons are placeholders, layout dimensions and transitions are approximations, and native game launch, per-event SFX, actual settings and Vita performance remain unimplemented. No hardware test or browser automation test has been completed.

## Native next step
Obtain ALVA-Store source with permission; replace the native renderer and implement the reference state machine using GXM/vita2d. Preserve all original library and launch code. Use independent BGM and short SFX channels with nonblocking loading and user volume controls. Verify transitions, sleep/resume and 60 Hz frame pacing on real hardware before publishing a VPK.
