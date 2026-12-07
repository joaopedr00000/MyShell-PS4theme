# Audio synchronization — new PS4 walkthrough

Source: user-provided PS4 Menu Walkthrough (-_f4FCM2jtw), 878.46 s, 29.97 FPS. Visual contact sheets at 2/20 s and detailed .25 s samples around login and selected navigation; first 180 seconds of audio compared to existing PCM assets with normalized high-pass waveform cross-correlation. Not a frame-by-frame validation of the entire recording.

| Video time | Observed event | Existing cue |
|---|---|---|
| 00:02.762 | Welcome confirmation, profile picker appears | 02 (r=.751) |
| 00:05.583 | Profile cursor movement | 01 (r=.888) |
| 00:08.378 | Confirm profile; picker fades | 02 (r=.844) |
| 00:10.50–10.75 | Home first appears | no premature login fanfare |
| 00:11.450 | Login sound during home presentation | 05 (r=.564) |
| 00:19.439 | Confirm content | 02 (r=.881) |
| 00:24.069 | Back from content | 03 (r=.795) |
| 01:02.564 | Options panel appears | 08 (r=.908) |
| 01:05.978 | Return to home | 03 (r=.806) |

Use cue 2 for both confirmations, cue 5 once .9s after entering home (adapted to the shorter launcher transition), cue 1 for actual cursor movements and cue 8 when Options/sort opens. Error modal uses existing negative-dialog cue; existing logout cue retained pending direct validation. Physical and touch actions share applied input tracking; login sound has independent mixer lane so subsequent navigation does not truncate it. Plugin direct-home return does not replay sign-in cue. Footer delay changed to 1.1s based on tester guidance, with original animation durations and touch bounds retained. No audio assets changed. Native hardware verification required; remaining effects not confidently identified are not claimed exact.

## Full audio cross-check
The complete 878.46-second audio track was also correlated against the longer and modal cues. Confirmed recurring cue 05 on subsequent home presentations at 714.854 and 837.963 seconds, cue 10 during user switch at 704.193 and 825.989, cue 06 when confirming Options actions (63.636, 563.874, 610.765, 631.798), cue 07 during panel dismissal (375.821, 407.453), cue 08 when opening Options (62.564, 375.299, 629.462), cue 11 at the software update negative dialog (415.224). Updated modal dispatch accordingly. Cues 04 and 09 have weaker/ambiguous matches; their assets remain untouched rather than assigning them to invented actions. No exact native hardware audio latency measurement.
