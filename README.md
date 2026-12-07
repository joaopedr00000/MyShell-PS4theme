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

---

# MyShell PS4theme — experimental companion pack

PS4-inspired personalization for the original MyShell launcher. [Build, install and native UI roadmap](docs/PS4_COMPANION.md). This repository does not contain the launcher source or a modified VPK.

---

# MyShell v1.4.0 🎮

**A PS5-inspired, customizable homebrew launcher for PlayStation Vita.**

[Download the latest release](https://github.com/ALVA-Store/MyShell/releases/latest) · [Changelog](CHANGELOG.md) · [Report a bug](https://github.com/ALVA-Store/MyShell/issues) · [English installation guide](docs/UPDATE_V1_1_EN.md) · [Guía de instalación](docs/UPDATE_V1_1_ES.md)

> **Current release:** v1.4.0 · **Title ID:** `MYSH00001` · Unofficial community-developed homebrew. Not endorsed by Sony or SteamGridDB.
>
> This launcher does not ship commercial games or ROMs. Images, sounds, fonts and other third-party resources remain subject to their respective owners' rights.

## What's new in v1.4.0 (includes unreleased v1.3.0 improvements)
- **Future carousel:** a new home layout with large horizontal artwork for the selected game, custom transitions, and Smooth Bounce animations in Future and Classic.
- **Dynamic Themes:** a new visual way to experience MyShell.
- **Animated WebP covers (experimental):** optional user-provided animated horizontal art for Future.
- **CRT effects:** Intense, RGB Phosphors, and experimental CPU Phosphors, now available across the MyShell interface.
- **More control over performance:** adjustable Future artwork preload (3, 5, 7, 10, or 15 nearby horizontal covers).
- **SteamGridDB artwork improvements:** horizontal artwork downloading, better aspect ratio, and caching.
- **Refined Settings and search:** clearer submenus, cleaner navigation, interface polish, and the ability to check for updates inside MyShell.
- **UI consistency:** alignment, selected-tab styling, Game Hub layout, and multilingual refinements.

[Full release notes — English](RELEASE_NOTES_EN.md)

## Install or update
1. Back up `ux0:/data/MyShell/` first.
2. Download **`MyShell.vpk`** from the release's **Assets** (not GitHub's automatic source archives).
3. Close MyShell and install the VPK with VitaShell **over the previous version**. **Do not uninstall MyShell first**.
4. Open MyShell and check profiles, artwork, Game Library, and existing settings.

The Title ID remains `MYSH00001`. Replacing the app does not intentionally erase user data stored under `ux0:/data/MyShell/`, but a backup is recommended.

## Personalization
- Custom avatars: `ux0:/data/MyShell/profile/*.png`
- Covers: `ux0:/data/MyShell/covers/`
- Backgrounds: `ux0:/data/MyShell/backgrounds/`
- Logos: `ux0:/data/MyShell/logos/`
- Game information: press **Square** on a selected game.
- Profile editing: **SELECT** at the welcome screen, or inside Settings → User Experience.
- Carousel size: configurable under Settings → Library.
- SteamGridDB: each user must provide their own API key at [SteamGridDB](https://www.steamgriddb.com/profile/preferences/api); never post that key publicly. HexFlow does not require this key.

## Music and PSP
- Music: `ux0:/pspemu/MUSIC/` or `ux0:/data/MyShell/music/` for compatible MP3/WAV files. `ux0:/music/` is a limited fallback.
- PSP ISO/CSO: `ux0:/pspemu/ISO/`; PSP/PS1 EBOOT.PBP: `ux0:/pspemu/PSP/GAME/<game-folder>/EBOOT.PBP`.
- Direct PSP/PS1 launch requires a separately configured `RETROLNCR` environment.
- Background music is **Beta**: it can stutter during heavy loading and does not follow the player into external games.

## Limitations & credits
MyShell is a homebrew launcher, **not** a replacement operating system for LiveArea. Video playback is not implemented. See [CREDITS.md](CREDITS.md) for project acknowledgments and dependencies. Report issues on [GitHub](https://github.com/ALVA-Store/MyShell/issues).

MyShell is developed by ALVA-Store with AI-assisted development. Review redistribution rights for all bundled artwork, fonts, music and other third-party resources before publishing.
