# Legion player bots

## Temporary equipment

- Reference checkout `Legends-of-Azeroth-Pandaria-5.4.8` at `febd6309`. Its automatic queue code tracks each filler against a player request, and its temporary PvP loadout protects the original item GUIDs. The Legion implementation uses its own 7.3.5 item templates, specialization checks and equipment APIs. Neither the reference checkout nor its database was modified.
- Replaced the fixed Pandaria endgame item lists and consumables. Bots select temporary equipment for eligible vacant slots from the native catalog. Existing equipment is preserved. Legion-level bots select Legion items. Temporary items cannot be saved or traded and are removed on regear or dismissal.
- The native regression opened the local 7.3.5 `Item.db2` and `ItemSparse.db2`, verified candidate weapons and armor selection, and exercised the actual item save and trade guards against the Release game library. The final linker used the in-tree Release game and scripts libraries. Canonical worldserver SHA-256 `16fdde01a026abd5e81f9f61ddae5418487d6a1f3bf286fb7e273679832200c8` matched the staged executable.
- Baseline and updated canonical worldserver both reached ready and shut down through the console with exit code 0 and empty stderr. The native test and both starts produced no new crashes, warnings, assertions or DB error entries. The pre-existing five SmartScript entries in `DBErrors.log` were outside this change and were retained.
- Equipping a live team, checking original occupied slots in the client, rotating gear on repeated logins and leaving an activity are separate checks. This stage does not add automatic matchmaking or activity-specific sets.
