# VitaOrbis

**A native PS4-inspired homebrew launcher for PlayStation Vita.**

[Download VitaOrbis](https://github.com/joaopedr00000/MyShell-PS4theme/releases/tag/final) · [Current source code](https://github.com/joaopedr00000/MyShell-PS4theme/tree/recovery/00.30-autoboot/native) · [Report an issue](https://github.com/joaopedr00000/MyShell-PS4theme/issues)

[English](#english) | [Português (Brasil)](#português-brasil)

**Version:** 00.30 — Direct Launch · **Title ID:** `ORBS00001` · **Platform:** PS Vita.

> **Audio and copyright notice:** The externally supplied music and sound effects are not part of the original source repository and are not included in the GitHub Actions source build. They are integrated separately during packaging for copyright and licensing reasons. See [Audio and complete packaging](#audio-and-complete-packaging--áudio-e-pacote-completo).
>
> **Aviso sobre áudio e direitos autorais:** As músicas e os efeitos sonoros fornecidos externamente não fazem parte do repositório de código-fonte original nem da compilação padrão do GitHub Actions. São integrados separadamente durante o empacotamento por questões de direitos autorais e licenciamento. Consulte a seção de áudio abaixo.

## English

VitaOrbis recreates the look and feel of the PlayStation 4 interface on the PS Vita. It is a standalone native C/VitaSDK application, not a PS4 emulator or a replacement for the Vita operating system.

### Features

- PS4-style welcome screen, user selection, home carousel, function area, folders, library and settings.
- Animated blue background, optional game artwork, native START button legends and smooth navigation.
- Installed-title discovery, recent activity, favorites, manual classification and library sorting by name, last use or installation date.
- PlayStation Store recreation with a **local installed-title catalog**, search, product pages, cart simulation, dynamic background and original-style 5.8-second loading sequence. No real PSN purchases or downloads.
- What's New based on local activity, Capture Gallery, Media Player, camera-based Playroom and a simulated offline Internet Browser.
- Local photo previews and experimental video playback (H.264/AAC MP4/M4V; compatible formats only).
- User/profile display, local system information where supported, 12/24-hour clock and low-battery notices.
- Independent background music and sound effects with adjustable volume.
- Direct Launch: a revised app launch sequence intended to avoid the system confirmation when leaving VitaOrbis.
- Optional VitaOrbisBoot V6 plugin for startup and automatic return to the home screen after a game closes.
- Six interface languages: English, Brazilian Portuguese, Spanish, French, Italian and German.

### Installation

1. Use a homebrew-enabled PS Vita with HENkaku/taiHEN and VitaShell.
2. Back up `ux0:/data/VitaOrbis/` and your taiHEN configuration.
3. Download **`VitaOrbis.vpk` from the [Final Version release](https://github.com/joaopedr00000/MyShell-PS4theme/releases/tag/final)**.
4. Install the VPK using VitaShell. If updating VitaOrbis, install over the existing app; do not uninstall first.
5. Launch VitaOrbis. The optional boot plugin is not required for ordinary launcher use.

**Use the complete release VPK (approximately 24.27 MB), not the minimal GitHub Actions build or the automatic source archives.** The CI build does not include all optional music, sound effects, visual assets and animations.

### Controls

| Control | Function |
| --- | --- |
| D-pad / left analog stick | Navigate |
| Cross | Select / open |
| Circle | Back (where available) |
| Up on Home | Open the function area |
| Down on a selected title | Information / details |
| START | Contextual options on a game or folder |
| L / R | Jump to first / last item in Home or Library |
| Touch | Supported interface interactions |

### Current settings

| Menu | Available options |
| --- | --- |
| Health and safety | System safety guidance |
| Network | Online game information on/off |
| Themes | Moving background; game backgrounds |
| Sound and Screen | System music; music volume; sound effects; effects volume (0–100%, 10% steps) |
| Language | English, Português (Brasil), Español, Français, Italiano, Deutsch |
| Date and Time | 12-hour / 24-hour time format |
| System | Refresh installed titles; diagnostics; limit Home content items; tester credits; install/uninstall auto-start plugin; PS button opens VitaOrbis (Beta) |

The Home content limit is 15 recent items (games/apps or folders); fixed system tiles and Library are separate. Turn off the limit in Settings → System to show all items.

### Automatic startup and return

The optional `VitaOrbisBoot.suprx` V6 plugin runs in SceShell without kernel hooks. Its return logic incorporates research and code adapted from [Vita-Return-to-Launcher](https://github.com/jimbob4000/Vita-Return-to-Launcher), under the MIT license.

- Open **Settings → System → Install auto-start plugin** to install or upgrade the bundled plugin, then restart the console.
- It installs under `*main` in the active taiHEN configuration, with a backup. Persistent CFW is needed for automatic startup.
- A game launched from VitaOrbis can return directly to Home when its process closes. Suspended games and same-title restarts are distinguished from completed sessions.
- Hold **D-pad Up or SELECT** on LiveArea to skip the return; new button or touch input can also cancel a pending automatic return.
- Hold **L + R** during an eligible redirect to disable redirects for the session.
- **PS button opens VitaOrbis (Beta)** is optional and off by default. It does not suppress the native system's PS-button functions.
- To remove the plugin, use **Uninstall auto-start plugin** in the same menu and restart.

Do not install another automatic launcher/return plugin alongside VitaOrbisBoot. Conflicting entries are detected; third-party plugins are not removed automatically. If needed, boot while holding L to skip taiHEN plugins, then correct your configuration.

### Current limitations

VitaOrbis is not a full PS4 operating system. The Store and Browser are offline simulations; PS Now and unsupported PSN services are not functional streaming or online services. Local/native data availability varies by firmware and account. BetterTrackPlug is not required or integrated. Direct Launch, the optional PS shortcut, automatic return and media compatibility remain subject to hardware testing; compilation and host replay tests do not guarantee console behavior. The Return V6 state-machine tests cover 11 simulated scenarios.

## Português (Brasil)

O VitaOrbis é um launcher homebrew nativo para PS Vita, inspirado na interface do PlayStation 4, desenvolvido em C com VitaSDK. Não é um emulador de PS4 nem substitui o sistema operacional do console.

### Funcionalidades

- Tela de boas-vindas, seleção de usuário, home, menu de funções, pastas, biblioteca e configurações no estilo PS4.
- Fundo dinâmico, capas e fundos dos jogos, transições suaves e botão START no lugar de OPTIONS.
- Detecção de títulos instalados, histórico recente, favoritos, classificação manual e ordenação da biblioteca.
- PlayStation Store local com catálogo dos jogos instalados, busca, páginas de produtos e carrinho simulado. Fundo animado e carregamento de 5,8 segundos. Não realiza compras ou downloads reais da PSN.
- What's New com atividade local, Galeria de capturas, Media Player, The Playroom com câmera e navegador simulado offline.
- Visualização de fotos e reprodução experimental de vídeos compatíveis (MP4/M4V H.264/AAC).
- Perfil, informações locais disponíveis, relógio de 12/24 horas e avisos de bateria.
- Músicas e efeitos sonoros com controles de volume independentes.
- Direct Launch: abertura direta de aplicativos, buscando eliminar a confirmação de fechamento do launcher.
- Plugin opcional VitaOrbisBoot V6 para inicialização automática e retorno à home após encerrar um jogo.
- Interface em seis idiomas.

### Instalação

1. Tenha um PS Vita desbloqueado com HENkaku/taiHEN e VitaShell.
2. Faça backup de `ux0:/data/VitaOrbis/` e da configuração taiHEN.
3. Baixe o **`VitaOrbis.vpk` da [release Final Version](https://github.com/joaopedr00000/MyShell-PS4theme/releases/tag/final)**.
4. Instale pelo VitaShell sobre a versão anterior, sem desinstalá-la primeiro.
5. Abra o VitaOrbis. O plugin de inicialização é opcional.

**Use o VPK completo da release (aproximadamente 24,27 MB), e não o VPK básico do GitHub Actions ou os arquivos de código-fonte.** O pacote básico não inclui todos os áudios, texturas e animações opcionais.

### Controles

| Botão | Função |
| --- | --- |
| Direcional / analógico esquerdo | Navegar |
| X | Selecionar / abrir |
| Círculo | Voltar, quando disponível |
| Cima na home | Abrir menu de funções |
| Baixo sobre um título | Informações / detalhes |
| START | Opções do jogo ou pasta |
| L / R | Primeiro / último item na home ou biblioteca |
| Touch | Interações compatíveis com a interface |

### Configurações atuais

| Menu | Opções disponíveis |
| --- | --- |
| Saúde e segurança | Orientações de segurança do sistema |
| Rede | Informações online dos jogos |
| Temas | Fundo em movimento; fundos dos jogos |
| Som e tela | Música do sistema; volume da música; efeitos sonoros; volume dos efeitos (0–100%, passos de 10%) |
| Idioma | Inglês, português brasileiro, espanhol, francês, italiano e alemão |
| Data e hora | Formato de 12 ou 24 horas |
| Sistema | Atualizar títulos instalados; diagnósticos; limitar itens na home; créditos do testador; instalar/desinstalar plugin de inicialização; botão PS abre VitaOrbis (Beta) |

O limite padrão da home é de 15 itens recentes, incluindo jogos, aplicativos e pastas. Os atalhos fixos do sistema e a biblioteca ficam fora desse limite. Desative a opção em Configurações → Sistema para exibir todos os itens.

### Plugin de inicialização e retorno

O `VitaOrbisBoot.suprx` V6 utiliza a lógica adaptada do [Vita-Return-to-Launcher](https://github.com/jimbob4000/Vita-Return-to-Launcher), de jimbob4000, sob licença MIT.

1. Entre em **Configurações → Sistema → Instalar plugin de inicialização automática**.
2. Se já utiliza uma versão antiga do plugin, instale novamente para atualizar o arquivo.
3. Reinicie o console.

O launcher pode iniciar automaticamente e retornar à home ao fechar um jogo aberto por ele. O plugin verifica se o processo realmente encerrou ou se está apenas suspenso, e considera reinicializações do mesmo título.

Para permanecer na LiveArea, segure **Cima ou SELECT** durante o retorno. Interagir com a LiveArea também pode cancelar um retorno pendente. **L + R** durante um redirecionamento permite desativá-lo naquela sessão. O atalho do botão PS é experimental e fica desligado por padrão.

Não utilize outro plugin de retorno automático simultaneamente. A desinstalação pode ser feita nas configurações do VitaOrbis, seguida de reinicialização. Em caso de problema na inicialização, segure L ao ligar o console para ignorar os plugins taiHEN e revisar a configuração.

### Limitações

A loja e o navegador são simulações locais. O VitaOrbis não fornece streaming de PS Now, compras na PSN ou serviços online de PS4. Os recursos nativos dependem do firmware e da disponibilidade dos dados. A integração BetterTrackPlug foi removida. A abertura direta sem confirmação, o botão PS, o retorno automático e a compatibilidade de mídia precisam de validação em hardware. Os 11 testes simulados do plugin não substituem os testes no console físico.

## Build from source / Compilar a partir do código

The maintained 00.30 native source is on `recovery/00.30-autoboot`. The default branch contains historical companion/prototype material; do not use it as the current native build baseline.

```sh
git clone -b recovery/00.30-autoboot https://github.com/joaopedr00000/MyShell-PS4theme.git
cd MyShell-PS4theme
cmake -S native -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j2
sh native/plugin/test-return.sh
```

Requires VitaSDK, libvita2d, the dependencies in [native/CMakeLists.txt](https://github.com/joaopedr00000/MyShell-PS4theme/blob/recovery/00.30-autoboot/native/CMakeLists.txt), Python 3 for packaging and a host C compiler for replay tests. Output: `build/VitaOrbis.vpk`.

### Audio and complete packaging / Áudio e pacote completo

**English:** The repository contains the audio playback implementation, decoder, mixer, configuration and packaging tools, but does not include the externally supplied music or sound recordings. These assets were added outside the original repository through a separate, local packaging step. This separation is intentional: third-party recordings may be subject to copyright and redistribution restrictions. The public source and CI build are therefore not identical to the complete VPK with external audio. The project's source-code licensing does not grant rights to any third-party audio. Anyone building or distributing a package with additional recordings must obtain the necessary permission or use appropriately licensed alternatives.

**Português (Brasil):** O repositório contém o código de reprodução de áudio, decodificador, mixer, configurações e ferramentas de empacotamento, mas não contém as músicas e gravações de efeitos sonoros fornecidas externamente. Esses recursos foram adicionados por fora do repositório original, em uma etapa separada de empacotamento local. Essa separação é intencional, por questões de direitos autorais e possíveis restrições de redistribuição. Por isso, a compilação pública do código-fonte e o VPK básico do GitHub Actions não equivalem ao VPK completo com os áudios externos. A licença do código-fonte não concede direitos sobre gravações de terceiros. Quem compilar ou redistribuir um pacote com esses áudios deve possuir as permissões necessárias ou utilizar alternativas devidamente licenciadas.


Use an authorized local ZIP named `VitaOrbis-Sounds-00.30.zip` containing these 15 files at the archive root:

| Paths | Format |
| --- | --- |
| `audio/main.ogg`, `audio/login.ogg` | Ogg Vorbis |
| `audio/sfx/01.pcm`–`audio/sfx/11.pcm` | Mono PCM, 48 kHz, signed 16-bit little-endian |
| `extras/error.ogg`, `extras/startup.ogg` | Ogg Vorbis |

```sh
python3 native/tools/package_sounds.py build/VitaOrbis.vpk VitaOrbis-Sounds-00.30.zip build/VitaOrbis-With-Sounds.vpk
```

This script checks archive integrity and preserves non-audio entries. It does not add missing visual assets. To preserve all visual resources, use a complete VPK already updated with the correct executable and bundled plugin as the input. Optional Easter egg animations also require their corresponding `extras/error.orb` and `extras/startup.orb` resources. Redistribute only assets you have permission to distribute.

## Diagnostics / Diagnósticos

Reports are local under `ux0:/data/VitaOrbis/`:

- `session.log` and `previous.log`: launcher diagnostics.
- `boot.log`: optional startup/return plugin diagnostics.

Include the firmware version, the exact VPK, plugin status, steps to reproduce and relevant logs when [reporting a bug](https://github.com/joaopedr00000/MyShell-PS4theme/issues). Review logs for private information before sharing.

## Credits / Agradecimentos

- **OlitroxBoii134** — hardware testing and feedback.
- **jimbob4000** — [Vita-Return-to-Launcher](https://github.com/jimbob4000/Vita-Return-to-Launcher), MIT-licensed return logic and hardware research; attribution and license included in the adapted plugin source.
- **ALVA-Store** — original MyShell project, historical repository ancestry.
- **VitaHomebrewDB** contributors, VitaSDK, libvita2d, HENkaku/taiHEN and the PS Vita homebrew community.

VitaOrbis is an unofficial community project, not affiliated with or endorsed by Sony. PlayStation marks and third-party artwork/audio belong to their respective owners. No commercial games or ROMs are included.

**Giving new life to a 2011 console. / Dando nova vida a um console de 2011.**
