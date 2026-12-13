# RTL 1.2.0 and graphics experiment

Based on the 00.30 experimental ValCover branch; preserves the exact final VPK assets by SHA-256. No release from this workflow.

Settings > Sound and Screen: Text DPI (100/105/110%, text metrics and draws together), Antialiasing (off/MSAA 2x; restart launcher). 960x544 and all layout anchors unchanged. MSAA trial disables itself on next boot if the first 120 frames never complete. Text scale is not physical DPI. FXAA deliberately omitted to avoid blurring PGF glyphs. Compare performance logs and screenshots before calling this stable.

Settings > System > Return to Launcher 1.2.0: select twice with touch or press Cross. Bundled official MIT user/kernel plugins are copied after checking exact sizes and SCE headers; package checks pinned SHA-256. The installer preserves unrelated taiHEN entries, backs up config as .rtl-orbis.bak, migrates owned VitaOrbisBoot and VitaOrbis-ValCover entries (retains files), and refuses other redirect/cover plugins or existing RTL configuration. Existing users of official RTL should update/configure using its official companion. On installation reboot, direct return is enabled with launchers=ORBS00001, hide_livearea=1, ps_menu=1, return_delay_ms=0, input_cancels=0; D-pad UP remains escape, lockscreen unchanged. The existing boot option is migrated if previously installed. To remove, use the official companion or restore the backup after checking subsequent tai config edits. Hold L at boot if necessary. Do not activate the old redirect or ValCover simultaneously. Real PS Vita firmware validation required; upstream tested on 3.65.

Credits: jimbob4000 / Return to Launcher (MIT); xerpi / libvita2d; OlitroxBoii134 for testing VitaOrbis.
