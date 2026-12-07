# PS4 reference / native integration (experimental)
Based on the supplied 10:02 PS4 recording. No fabricated catalog, friend names, notifications or trophies.
- Home defaults to What's New after login and plugin return. What's New has four local sections, installation and activity from app metadata, trophy and notification records from read-only system SQLite.
- Notifications: ur0:shell/db/app.db, tbl_newevent (Vita Dev Wiki). Trophies: trophy_local.db, schema cross-checked against Apollo Vita, time_unlocked. Friend IDs: existing NP Basic probe, paged up to 128. Access can fail on actual firmware; unavailable is distinct from an empty list. No PSN login or sync is implemented.
- Communities visual navigation only, explicit not-implemented notice.
- Store shell follows reference; Search preserves egg_try(2,0). No fake products, prices, cart or downloads.
- START opens/closes Options for installed title on Home/Library. App launch animates then swaps the last frame before URI handoff.
- Library uses animated selection and existing real local categories, not fictional PSN purchases.
- No changes to plugin, account lookup or existing assets. Hardware validation still required.
