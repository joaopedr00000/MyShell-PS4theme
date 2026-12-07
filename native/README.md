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


## Alpha 00.15 — reference motion
Based on the supplied 602 s PS4 menu recording (19–26 s profile entry, 517–540 s carousel/options, 540–570 s library, 577–585 s function row). Added single-scene out/in alpha+vertical travel transitions (150/280 ms approximations), profile card scaling, continuous background, compact home tiles with title adjacent to selection, left anchored carousel and time-based easing, function row vertical reveal and dimmed lower tiles, three-column library with scroll and bounded 24-entry cover cache, right-side Options drawer (Triangle/Select; Start, favorite, Information, Close), and short launch fade. Existing control actions retained via menu, no footer hints restored. No fake PSN services, no new proprietary assets committed; private 00.14 media retained. Exact PS4 timing and GPU performance not yet hardware-validated; avatar/friend diagnostics unchanged pending logs. No boot firmware imitation. The source video contains PS4 footers; they remain hidden per user request.


## Alpha 00.16 — dynamic background / reference fidelity
Reference frames sampled from the supplied 602 s PS4 recording at 10–23, 29–65, 95–110, 260, 330, 480–540, 570–595 s show broad translucent ribbons shifting across the screen at varying angles/curvature, continuous movement between pages, deeper welcome palette and neutral cobalt home theme. Replaced horizontal sine strips with two curved rotating soft-band ribbons; continuously eased welcome/home palette, direction/position/brightness variation, real-time phase. Game artwork is an extension of the reference: source-over crossfade between two resident cached backgrounds (or neutral animated theme) with complementary weights, three bounded textures, no per-frame decoding, dwell/rapid-scroll gating and negative-cache for missing art. Async cover priority and background prefetch; accept mailbox even while fades run. 1920x1080 bounded input, JPEG half-size decoding and 960px longest-side output. Gentle zoom/pan and selection inertia; foreground readability gradient. Overlapping page dissolves instead of blank midpoint; Options isolates and moves selected tile while drawer slides. No new proprietary assets, retains private 00.15 media and no footer hints. Background cache counters in perf log. Timing approximations; runtime memory, visual quality and FPS unverified on Vita. Avatar and friends diagnostic probes unchanged.


## Alpha 00.17
Circle on home is a no-op; Power submenu offers local switch user/logout/exit. Six UI locales (English, pt-BR, Spanish, French, Italian, German), persistent selection. Boot sequence based on reference: PS mark, health/safety notice ~3.7 s including fades, PS Vita mark enters center and travels up before welcome text; initial X gated until sequence ends. Safety menu available in Settings. Library raster texture sourced from supplied reference, used on home/functions/header. Optional online descriptions in Details: read-only HTTPS worker serialized after avatar, VitaHomebrewDB catalog exact Title ID first (disambiguation by name), exact normalized name fallback, then Wikipedia summary exact-title plus software/game evidence, localized Wikipedia then English fallback. Bounded catalog (4 MiB) and response, persistent local per-title/per-language cache, source label, no guessed descriptions. Only explicit Details screen fetches metadata; no PSN credentials transmitted. Catalog may contain English descriptions; no automatic translation. Native TLS, API availability, fonts, precise timings and Vita performance not yet hardware-tested. Public CI omits private media; private package retains previous audio and raster assets.


## Alpha 00.18
Reference 29–31 s: transient home footer slides up/down in ~300 ms, ~2.2 s hold; real L/R jump to first/last, footer username and cosmetic Plus; loading shapes only during actual art work. Reference 295–320 s: compact categorized Settings with thin rows, selection movement and subpages; supported settings only. Notifications, Friends, Messages, Profile, Trophies and Power have dedicated reference-inspired pages, no fabricated PSN data. All 6 locales retained. Offline compact VitaHomebrewDB catalog snapshot (1538 entries; https://github.com/DrDecki/VitaHomebrewDB, author metadata retained and attribution displayed) ships inside VPK; exact ID, then unique normalized name; user cache remains first. MediaWiki Action API redirects/extracts, English fallback, REST fallback, then exact-name Steam PC edition (explicitly labeled; undocumented and best effort). Local ID always shown on failure. HTTP setup optional resolve/auth knobs no longer abort; TLS verification/redirect restrictions retained. Detailed metadata native status logged; network not tested on console. No generic bottom button hints restored, only reference home L/R and user strip. Hardware testing required.


## Alpha 00.19 — function row fidelity
Rechecked supplied PS4 video at 32–34s and 580s. Eleven evenly spaced function slots (Plus, notifications, friends, communities, events, messages, party, profile, trophies, settings, power), small dimmed inactive icons, enlarged active icon and label below, persistent clock, game row slides down; removed non-reference text above icons. Profile uses local avatar only, Plus cosmetic, unsupported PSN pages explicitly unavailable. Library remains reachable via home tile and START. Private package uses raster silhouettes extracted from the reference, including communities/events/party and improved shoulder keycaps adapted from L1/R1 to L/R. Actual L/R jumps unchanged. Preserve private LiveArea and audio assets. Hardware testing pending.


## Alpha 00.20
Home carousel shows up to 15 installed titles (most recent VitaOrbis launches first, alphabetical fill), Library always at end. System setting disables limit; L/R jump to endpoints. All detected installed homebrew remains in Library, independent of Games/Applications type. Catalog snapshot 1538 entries (VitaHomebrewDB types 1 original, 2 port, 4 utility, 5 emulator); exact ID then unique name; unknown remains homebrew, no automatic installs. Triangle/SELECT options on home or Library provide manual Game/Application/Automatic per-title persistence, full Information page. Extended descriptions up to 2047 bytes and scroll; source/language labeled. Legacy Sony Chihiro public Content ID lookup experimental, no auth; localized MediaWiki and Steam PC fallback, long offline catalog description, English alternatives. Old short caches bypassed; offline option still allows cache/catalog. No promise of translated descriptions when source lacks locale; PSN and Vita hardware tests pending.

Follow-up: select the most recently launched title on startup, cache wrapped description lines rather than measuring on every rendered frame, use MediaWiki canonical article interlanguage links for translated titles, fall back to US store for unavailable regional metadata. Classification precomputes normalized installed names. No external translation service or guaranteed Sony legacy endpoint availability.


## Alpha 00.21 — Capture Gallery
Original supplied PS4 reference inspected at 488–516 s: Capture Gallery tile, album grid, lateral filters, media grid, fullscreen screenshot. Integrated local gallery shortcut before Library, not counted among 15 installed recent titles. Read-only worker scans ux0/uma0 picture and video plus ux0:/data/VitaOrbis/media (2048 files, depth 9). All/Screenshots/Camera/Video Clips albums, Photos/Videos filters, asynchronous bounded photo thumbnails, full-screen JPG/PNG, next/previous, MP4/M4V native SceAvPlayer experimental H.264/AAC playback with GPU-mapped buffers, separate PCM audio worker, pause, seeks 10/30 sec, overlay auto-hide and BGM suspension. No file deletion, no video thumbnails yet (MP4 placeholder); folder categories are Vita adaptations; only accessible filesystem media, not Sony protected media database. Existing image decoder limits (8 MiB encoded, 1920 edge/2.07MP) apply. Video compatibility and actual audio/seek/performance must be hardware-tested. Icon extracted from original 488 s reference, private package retains audio/LiveArea. API reference: https://docs.vitasdk.org/group__SceAvPlayer.html.


## Alpha 00.22 — gallery fix
Hardware session-2.log: gallery indexed 30; five AV init values 0x815785E0, 0x815510C0, 0x81561160, 0x81561200, 0x815612A0. Signed comparison rejected pointer-like handles before AddSource. Explicit validity flag accepts positive handle or aligned negative pointer in mapped user memory, rejects unmapped error values; all lifecycle checks use flag, AV module loaded once, close logged, launcher textures released before decoder allocation. Log AddSource status and first video frame. Full photo request completion tracked. Corrected private gallery raster crop from original 1920x1080 frame; no change to other media. Actual playback still needs hardware validation.


## Alpha 00.23 — PS4-style ordering
System SQLite (SceSqlite) reads app.db read-only, allocator setup, no external SQLite package. Last launch and first install keys 1281097414 and 2722548093 (cross-checked with https://github.com/fthdgn-gh/pocket-shelf/blob/main/core/src/library/played.rs). Latest system/local launch first, legacy local order fallback, install date for unplayed, title/ID ties; 15 titles, Gallery and Library separate. Legacy history migration adds UTC local launch timestamp. Library sort: A-Z/Z-A, Recently used, Install date; Square or Up on first grid row, X applies and persists, Circle closes. Unknown dates last, no guessed timestamps. No database mutation. Runtime system SQLite and date availability require hardware test. Previous gallery fix unchanged.


## Alpha 00.24 — system applications and alternate playback
Fixed Store, What's New, Capture Gallery, Browser, Media Player, The Playroom and Library tiles outside recent title limit. Store/Browser delegate to native Vita apps; What's New uses real local launch history; Media Player offers integrated photo/video gallery, native Videos/Music (local music, not PS Music streaming); Playroom is Vita adaptation with Welcome Park and symbol/controller demo, not original AR. No Remote Play, SHAREfactory, Live from PlayStation, PlayStation Music or TV & Video tiles added. Manual AvPlayer start enumerates and enables streams, with automatic mode retry via Triangle and native Videos library via Square. Native Videos opens its library, not necessarily selected filesystem clip. Hardware playback not verified. Build version marker alongside session.log.


## Alpha 00.25
System tiles never launch native Vita system applications. Store is a local installed-title catalog with category sidebar and grid; Browser is an offline UI with local pages/tabs, no web engine; PSN services are not queried (local profile and cached/local avatar only; existing optional online game metadata remains independent). Playroom reads real front/rear Vita camera via SceCamera ABGR QVGA, separate acquisition thread, symbols and effects, stops/releases camera on exit. No recording or network transmission. Existing game launching preserved. MP4 manual mode uses local file callbacks, auto mode uses default I/O; diagnostics log read count. Independent software MJPEG AVI reader (up to 640x480, silent, simple RIFF AVI, experimental); not an MP4 decoder. Media Player diagnostic clip paths app0:/media-test/sample.mp4 and sample.avi for private package. Square selects software test on diagnostic screen; X retry, Triangle toggles native mode. No external video application. Runtime hardware verification pending.


## Alpha 00.26 — Orbis Net
Native offline browser with eight fictional websites plus directory, three independent tabs, per-tab history/back/forward, local article pages, search directory links, distinct search/social/news/encyclopedia/gallery/store layouts. All URLs use local:// and reserved .invalid names. No HTTP, logins, real transactions or external browser. Original fictional static content and procedural illustrations; no actual streaming inside ClipTube. Existing offline system apps, camera and video diagnostics preserved. Browser content currently English; hardware navigation/rendering not yet tested.


## Alpha 00.27
Hardware log confirms valid AvPlayer handle and successful AddSource for user file and diagnostic MP4, but no first frame before exit (4–5 s). Default native autoStart with standard file I/O; event callback tracks READY and state IDs; manual native I/O fallback and separate custom I/O mode, immediate Triangle switching. Per-second stream count, events, buffer allocation/failures and read count in logs; loading status visible. Separate MP4/MJPEG diagnostic menu items, no external app. Hardware playback not yet verified. Orbis Net expands to six entries per site, distinct graphics, pagination, localized PT-BR/English article content, local session likes/saves; no actual web, payments or accounts. Other locales use English content. Existing private assets unchanged.


## Alpha 00.28 — static PlayStation homepage
Replaces Orbis Net and all fictional pages with a single native-rendered offline PlayStation homepage mock, using the existing local PS logo, white navigation, corporate header and fixed blue hero. The displayed URL is decorative; no HTTP, editable URL, sign-in, real links, tabs or dynamic content. Attempts to open links/change sites display the humorous localized message ("Ok, isso aqui ainda não é um PS4!" in Brazilian Portuguese). X/Circle dismiss; Circle from the page returns home. PT-BR/English page copy; dialog joke in six existing languages. Unofficial simulation, not a live or pixel-identical snapshot of playstation.com. No changes to gallery, camera, metadata, music or other system apps. Hardware testing pending.


## Alpha 00.29 — browser negative dialog sound
When the offline browser joke dialog first opens, dispatch dedicated SFX bank 11 (user-provided Src13 Se Dlg Show Nega, mono 48 kHz signed 16-bit PCM). Prioritize it over the generic confirm/back cue, so one negative dialog cue plays per opening; dismissing is unchanged. Respects existing SFX enable/volume, uses existing audio mixer. Original ten sounds retained. Private VPK includes audio/sfx/11.pcm; public CI uses existing synthesized fallback if absent. No other functional changes; hardware test pending.


## Alpha 00.30 (private test)
Optional private animation resources in app0:/extras (ORB1 zlib RGBA frame sequences and separate 48 kHz OGG audio). No video engine. Browser overlay uses alpha; PSN Store Triangle Search plays false search, same error clip, then full-screen startup, returns HOME. Browser returns to existing notice. 1% browser and 2% Store, independent persistent one-time markers, forced tests never write markers. Circle aborts safely. System settings test rows enabled by ORBIS_EGG_TEST=ON for test builds; official builds must set OFF. Audio capped at 35% SFX level and original music restored. No externally supplied assets committed. No hardware verification yet.

## Isolated 00.30 recovery candidate
Uses the public 00.30 source baseline, not the 00.31/00.32 revisions. Private VPK resources must be kept byte-for-byte and repackaged locally with only the rebuilt eboot.bin. Store-only visual and navigation changes (header Search/Cart, dark rail, square 2-row cards); repeatable address/Search easter eggs without Settings test buttons; shared login logo fix; credits to OlitroxBoii134. Gallery player, music, artwork pipeline, theme, other system pages unchanged. No private media committed. Exact equivalence to the privately built executable and hardware behavior are unverified.

## Experimental local MP4 player (isolated 00.30 video branch)
Direct AVC/AAC codec path adapted from ThePurpleChat and TwitchonVita; VitaFlux uses the same attachment-player ancestry. Reads only moov and bounded individual samples; native H.264 and AAC, pause/seek, original full-screen gallery overlay. AvPlayer remains a fallback when opening fails. No changes to Store, login, home, theme, private assets or gallery grid. Hardware and exact AV synchronization remain unverified; ordinary nonfragmented H.264 MP4/M4V only for direct path. Maximum file size 2 GiB; no HEVC/VP9 claim.

## Optional auto-start experiment
Settings > System > Install/Uninstall auto-start plugin. User-mode SceShell module under *main, active taiHEN config (ux0 first, then ur0), backup and checked replacement, restart requested only after config update. SELECT skips redirect, L+R disables redirects for session. Exit VitaOrbis leaves original LiveArea; manual reopening re-arms. Uses documented app-specific URIs for supported native titles instead of psgm; unrecognized NPXS titles are not launched blindly. No changes to theme, audio, Store mock, browser mock or player. Requires persistent CFW for cold boot; firmware and hardware behavior not yet verified. ThePurpleChat public main did not expose the plugin installer; implementation independent, inspired by documented VitaAutoLauncher and VitaXMB behavior.

## AutoBoot v2
Direct home on cold boot and return; explicit launch handoff and full process list, including suspended apps. Media Player hides both test entries, normal playback unchanged. Update plugin by uninstalling the old version and reinstalling after restart. Hardware verification pending.

Video thumbnails: gallery worker extracts a real H.264 frame from local MP4/M4V, downsamples to 192px and uses existing thumbnail cache/render-thread upload. No audio or full playback texture for preview; serializes playback with pending thumbnail jobs. Unsupported formats retain video icon. Hardware verification pending.

## AutoBoot v3 regression recovery
Restore the exact 16-slot AppMgr query and LiveArea readiness check from build 44 (hardware-confirmed cold boot). Direct-home marker is best effort, not a gate on launch. Explicit app launch handoff augments return detection; no changes to launcher executable source, thumbnails, theme, or sounds in this revision. Cold boot and return require hardware retest. Uninstall/reinstall the optional plugin to update its installed copy.

## Native account display name
Read /CONFIG/SYSTEM/username before drawing the UI, then prefer the validated public Online ID from sceNpManagerGetNpId when available. Login, home and profile share player_name. No credentials, account identifiers or names written to logs. Guest/New User remain local placeholders. PS-button interception and system-wide social integration remain separate research tasks.


## VitaOrbis — compilar com os sons / building with sounds

O launcher nativo está em `native/` (ID `ORBS00001`). O decodificador de áudio é compilado normalmente; as gravações são recursos opcionais. Use um ZIP local autorizado chamado `VitaOrbis-Sounds-00.30.zip`, com os caminhos abaixo na raiz, sem pasta extra.

| Arquivo | Formato e finalidade |
|---|---|
| `audio/main.ogg` | Ogg Vorbis, música da home |
| `audio/login.ogg` | Ogg Vorbis, música de login |
| `audio/sfx/01.pcm` a `audio/sfx/11.pcm` | PCM mono, 48 kHz, signed 16-bit little-endian |
| `extras/error.ogg` e `extras/startup.ogg` | Áudios opcionais dos easter eggs |

O pacote de referência tem 15 arquivos extraídos sem conversão do VPK completo Build49. SHA-256 do ZIP: `30ddef9f1252a6f650d38bd07e22c4c44e0f34eb128fb00a16b55d33f1decf20`. O ZIP não está incluído no Git; mantenha sua cópia local e redistribua apenas gravações autorizadas. Não contém imagens, LiveArea nem animações .orb.

Com VitaSDK, libvita2d e Python 3 instalados (Linux ou WSL), execute a partir da raiz:

```sh
cmake -S native -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j2
python3 native/tools/package_sounds.py build/VitaOrbis.vpk VitaOrbis-Sounds-00.30.zip build/VitaOrbis-With-Sounds.vpk
```

O script valida os ZIPs e verifica que os 15 sons e todos os outros arquivos do VPK foram preservados byte por byte. Para manter também os recursos visuais privados, use como entrada um VPK completo já atualizado com o executável compilado; o VPK básico do CI não contém esses recursos. Instale a saída pelo VitaShell. As animações dos easter eggs exigem também os arquivos `extras/error.orb` e `extras/startup.orb` correspondentes.

English: compile normally, then run the Python command above with your authorized local sound archive. The script preserves all non-audio resources and verifies the result. Do not publish third-party recordings without permission.


## Account hotfix
The account probe now runs independently in the avatar worker. Read only OID from ux0:/id.dat as local fallback; ignore synthetic userNNN registry names; prefer valid native PSN Online ID when available. No new social-service initialization, no account values logged. Hardware verification pending.

## AutoBoot v4 — optional PS shortcut
Settings > System > PS button opens VitaOrbis (Beta). Off by default. Read-only shell controller polling (25 ms), short press/release <=350 ms with 200 ms chord guard; requires observed LiveArea foreground. Never consumes system controller events, never kills a game or hides native dialog. Native launch flag 0x20000 follows VitaXMB NoLiveArea precedent; the system may ask to close a suspended game, or refuse. Direct-home marker is consumed at startup or resume. V3 cold boot and ordinary return logic retained. Existing installed plugin must be uninstalled, then reinstall from new VPK and enable option. Hardware validation required for PS bit, long hold, screenshot, native dialog and normal V3 behavior. No visual/audio asset changes.
