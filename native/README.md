# VitaOrbis native alpha (00.01)

Standalone native C/VitaSDK implementation, not a modified MyShell binary. Title ID ORBS00001, independent data directory ux0:/data/VitaOrbis/. No plugin, system replacement or automatic boot. MyShell source is unavailable in the public fork.

Build with VitaSDK (including libvita2d) using `cmake -S native -B build && cmake --build build`. The GitHub Actions workflow builds an unsigned-homebrew VPK artifact, not a public release. Install on a homebrew-enabled Vita using VitaShell only after successful compilation. No hardware test has been performed.

Initial implementation: procedural blue waves, profile selection (visual only), horizontal installed-title carousel, upper function row, information view, library, controller/analog navigation, local SFO titles and icon cache, AppMgr launch request, separate login/home background audio thread, simple original synthesized button sounds. The titles are scanned from ux0:app only, with a limit of 512. The system clock, battery and launch requests need on-device validation. UI and wave animation are approximations; there is no touch UI yet, dynamic artwork, authentic PS4 SFX bank, PSN, PSP/PS1 direct launch, persistent profiles, automatic return, or guaranteed 60 FPS.

Audio: run `python3 native/tools/prepare_audio.py /path/to/private/mp3s` (requires ffmpeg), then copy the generated audio folder to ux0:/data/VitaOrbis/audio/. PCM is 48 kHz stereo s16le and consumes roughly 97 MB for the supplied login and main files together. The original MP3 files are unchanged and not included in the VPK or GitHub. 03 Sound.mp3 is not a mapped event bank and is not used. The default synthetic effects are placeholders. Audio loops from start to EOF; exact original loop points are not established. SELECT toggles audio. This is a standalone prototype, and the prior browser preview remains available for design comparison only.


## Audio update 00.02
The provided PCM files are still separate, not bundled publicly. Copy the `VitaOrbis` directory from the private audio pack into `ux0:/data/`. The launcher now tries the BGM audio port and falls back to MAIN, explicitly sets channel volume, reports missing files and audio errors, and writes `ux0:/data/VitaOrbis/audio.log` (overwritten at startup). It also accepts optional app0:/audio PCM files if privately packaged. SELECT toggles music and provisional effects. Original per-event PS4 sound effects are not yet mapped. No on-device audio test has been performed.


## Alpha 00.03
Audio code and assets disabled by request; no PCM or OGG shipped. A later OGG decoder is not yet implemented. Covers use the local LiveArea startup image (template.xml, common filenames, then icon0 fallback). Backgrounds use LiveArea background images, with selection debounce and fade. Local optional overrides: ux0:/data/VitaOrbis/covers/TITLEID.png and backgrounds/TITLEID.png (also JPG). No network downloads. Category inference uses SFO and title-ID heuristics and can misclassify titles; Recent records successful launch requests, Favorites toggled with Triangle. Library categories: All, Games, Applications, Homebrew, Recent, Favorites. Logs: ux0:/data/VitaOrbis/session.log and previous.log (rotated each boot), no network transmission. Logs include titles by ID, image source paths, category, selections and launch return codes. No hardware test yet.

## Alpha 00.04 — visual polish
Original 24-unit vector glyphs drawn as batched GPU triangles; no external icon assets or fonts added. Function area adds icons for Notifications, Friends, Messages, Profile, Trophies, Library, Settings and Power (returns to Vita; online PSN functions are explicitly unavailable). Category and controller hints have matching glyphs. Dynamic blue background uses GPU gradient and mesh ribbons instead of hundreds of individual draw calls, with a subtle pan/zoom for selected game backgrounds and smoother tile/fade animation. Settings allow persistent motion and game-art toggles. Audio remains disabled pending user-provided OGG and decoder implementation. No measured FPS or hardware validation yet.

References: Sony PS4 Quick Start Guide CUH-2215A (function/home/content info areas), https://manuals.playstation.net/document/pdf/CUH-2215A-6.5_1.pdf ; PS4 folders https://blog.playstation.com/archive/2016/09/13/how-to-organise-your-games-and-apps-with-ps4-folders ; PS4 theme architecture https://www.psdevwiki.com/ps4/Themes ; libvita2d GPU drawing API https://github.com/xerpi/libvita2d/blob/master/libvita2d/include/vita2d.h . Icon shapes and ribbons are original approximations, not Sony assets.


## Alpha 00.05
Extended homebrew filesystem permissions (VitaSDK UNSAFE flag; installation warning is expected). Reads app.db only if SQLite is available in the SDK; never edits the system database. Scans canonical Vita mount paths and logs scan return codes, candidates and missing metadata; physical apps with an eboot can still appear by title ID if metadata is unavailable. Home row keeps games visible with Library at the end, hides the function row until Up, and slows/raises animated waves. Compact status bar shows profile and trophy symbol without a fabricated trophy count. Audio remains disabled. Hardware verification required.


## Alpha 00.06 performance hotfix
Preserves 00.05 discovery, categories and disabled audio. One synchronous artwork decode per frame maximum, 18 cached cover entries with protected visible entries, stricter dimensions for PNG covers/backgrounds (oversized files fall back; JPEG checked after decode), canonical mount paths and uma0 art lookup. Selected background is cleared immediately on selection change and loads only after a 450 ms dwell when covers are ready. The carrousel calculates cumulative actual animated tile widths with an 8 px gap; animation is time-based. Reduced ribbon mesh complexity. Logs are buffered and flushed periodically, with per-3-second FPS, frame and work timing, slow-frame count and artwork latency. These are hypotheses and a mitigation, not a verified speedup on hardware. Synchronous decoding may still cause individual spikes. If needed, next iteration moves decode off the render thread and caches resized art on disk.


## Alpha 00.07 — menu BGM
OGG Vorbis (48 kHz stereo) playback in an independent lower-priority thread, 1024-frame output buffer, loop at EOF, half hardware volume. Music starts after login and stays on through the launcher menus; settings toggle is persistent. No SFX or login music. The public CI VPK contains the decoder but no copyrighted track; a private VPK can be repacked by adding audio/main.ogg at the archive root. The decoder tries app0:/audio/main.ogg first, then ux0:/data/VitaOrbis/audio/main.ogg. Session logs record music state (1 ready, 2 missing, 3 format/decode error, 4 audio error, 5 output) and error codes. Runtime performance and audio quality not yet verified on Vita.


## Alpha 00.08 — welcome and sound
Separate welcome screen based on the supplied PS4 reference, before local profile selection. X or START advances (physical PS button remains assigned to Vita system). Optional private app0:/ui/welcome_logo.png, fallback PS4 text. OGG login.ogg starts at welcome, remains across profile selection, then main.ogg starts when entering home; one streaming decoder and port, 320 ms fade-in on track/port switches. Volume 0–100% in 10% steps (left/right when selected), default 100%; persistent system music toggle. Private supplied tracks are gain-adjusted offline and embedded separately from public CI; no Sony media committed. Removed indiscriminate vs0:app enumeration because logs showed 56 raw system entries; metadata lookup for registered NPXS entries can still use vs0. Existing perf logs and optimizations retained. No hardware verification. Reference: https://youtu.be/3uFWnIGmiMQ (title only accessible); previously supplied PS4 footage at 9–18 s.


## Alpha 00.09
Async CPU PNG/JPEG decoding in one lower-priority worker with an atomic single-job mailbox; texture creation/upload/free stay on render thread. Stale results rejected by generation and selection; thumbnails capped to 192 px longest side. Explicit GPU completion before transient pool reuse, pixel-snapped tiles and carousel clipping target reported flicker (not confirmed on hardware). Three original synthetic UI cues (navigation, confirm, back) mixed in the existing audio thread with independent persistent toggle; not Sony recordings. Welcome and home OGG playback retained. Private assets from 00.08 may be repacked unchanged. Perf and async pipeline logs retained. No hardware test yet.


## Alpha 00.10
Private VPK uses user-supplied mono 48 kHz s16le cues at audio/sfx/01.pcm–10.pcm. Bounded bank preload (<1.8 MB), playback mixed on existing worker with independent persistent SFX volume and on/off. Navigation, confirm, cancel, profile navigation/login/logout and menu/options transitions use mapped assets; game boot sound is reserved, not triggered before launch. No third-party media committed. The public CI VPK retains a synthetic fallback. Local avatar.png override; otherwise read avatar URL at 0x38 in ur0:user/00/np/myprofile.dat (ONEMenu precedent), restrict to Sony hosts and HTTPS with certificate checks/no redirects or authentication, attempt one bounded download on a separate worker and cache by URL hash. PNG decode capped at 512x512, downsample to 128x128; texture uploaded once by render thread. Profile label attempts public online ID via NP manager and falls back to Player. No credentials or URL logged. Native PSN lookup/TLS availability are experimental, no hardware validation. Existing 00.09 scrolling improvements preserved. For manual fallback copy a PNG to ux0:/data/VitaOrbis/avatar.png and restart.


## Alpha 00.11
Tester-confirmed sound mapping: Src20 Se Log Login (bank 05) plays when X/START advances from Welcome to Select a user. Confirming a profile uses the regular Decide cue (bank 02). Login BGM remains continuous across the welcome/profile transition. All other 00.10 features unchanged. Hardware verification pending.


## Alpha 00.12
Hardware logs from 00.10 showed both artwork and avatar thread creation failing with 0x80028023 (SCE_KERNEL_ERROR_ILLEGAL_PRIORITY). Both now use 0x10000110 (the known working music worker priority), with 0x10000100 fallback and separate creation/start diagnostics. No claim of restored artwork or PSN avatar until hardware validation. Preserves 00.11 welcome cue, all private assets and previous rendering changes. Refresh scan remains synchronous; the reported 399 ms refresh spike is not addressed here.


## Alpha 00.13
Prioritize square icon0.png over wide LiveArea gate artwork (custom covers still first). Trim transparent margins on the CPU worker and fill square carousel tiles by stretching fallback artwork. Library thumbnails use square cover crop. Pixel-align selection outlines. Fade old backgrounds into neutral theme before loading new art; overlay fades with artwork. Welcome logo looks for ui/vita_logo.png, fallback PS VITA text. Avatar network config moved from template to request, no cookie engine initialized; resolve retry=1; logs record the failing stage and exact native code. TLS verification retained, no redirects/auth. Hardware testing pending. Refresh installed titles remains synchronous. Private music and effects unchanged.


## Alpha 00.14
Private package adds eight raster icon textures extracted from user-supplied PS4 reference imagery and the supplied Vita wordmark. Top bar: cosmetic Plus, Info, Friends, Trophy, presence marker only when NP service explicitly returns ONLINE (state 3). Function row uses raster textures for corresponding icons. Footer button legends removed everywhere; central welcome X prompt retained. Experimental read-only NP probe at 60 s intervals on separate worker: service state, total friend count, up to 16 list entries to validate ABI. No unverified NP Basic initialization, no credentials or friend identifiers logged, no online count inferred from total. Friends screen reports total only when available. Individual presence ABI still unverified. Existing avatar HTTP diagnostics retained pending 00.13+ hardware logs. All audio and artwork improvements preserved. Public build omits external media; private package injects assets separately. Hardware validation pending.
