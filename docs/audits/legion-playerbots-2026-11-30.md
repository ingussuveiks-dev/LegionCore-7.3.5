# Legion player bots

## Temporary equipment

- Reference checkout `Legends-of-Azeroth-Pandaria-5.4.8` at `febd6309`. Its automatic queue code tracks each filler against a player request, and its temporary PvP loadout protects the original item GUIDs. The Legion implementation uses its own 7.3.5 item templates, specialization checks and equipment APIs. Neither the reference checkout nor its database was modified.
- Replaced the fixed Pandaria endgame item lists and consumables. Bots select temporary equipment for eligible vacant slots from the native catalog. Existing equipment is preserved. Legion-level bots select Legion items. Temporary items cannot be saved or traded and are removed on regear or dismissal.
- The native regression opened the local 7.3.5 `Item.db2` and `ItemSparse.db2`, verified candidate weapons and armor selection, and exercised the actual item save and trade guards against the Release game library. The final linker used the in-tree Release game and scripts libraries. Canonical worldserver SHA-256 `16fdde01a026abd5e81f9f61ddae5418487d6a1f3bf286fb7e273679832200c8` matched the staged executable.
- Baseline and updated canonical worldserver both reached ready and shut down through the console with exit code 0 and empty stderr. The native test and both starts produced no new crashes, warnings, assertions or DB error entries. The pre-existing five SmartScript entries in `DBErrors.log` were outside this change and were retained.
- Equipping a live team, checking original occupied slots in the client, rotating gear on repeated logins and leaving an activity are separate checks. This stage does not add automatic matchmaking or activity-specific sets.

## Dungeon and Raid Finder

- After its wait threshold, the world thread can reserve offline characters from the configured bot-only account for a genuine player queue. Native specialization roles, Dungeon Finder locks, compatible selections and proposal processing apply. A complete proposal containing a filler must contain its requester, and a filler is ineligible to lead that proposal. The player still chooses whether to accept.
- Server-controlled sessions complete the native transfer callbacks at the world update boundary. Filler cleanup follows the owning queue or instance party. The code removes the prior direct character-bind and group-row deletion, and the prior bot script no longer relocates unrelated creatures. Server-controlled characters skip ordinary character saves and Dungeon Finder rewards.
- The native regression exercised role reassignment and rejected an overfilled healing role through the real game library. The staged link and deployed map contain `JoinLfgFiller` and `LegionBotWorldScript`. Canonical worldserver SHA-256 `17eb53c29c2d29a9347435c76646c3154ed6d081b3fdf502050d15dd16ec1628` matched the verified stage.
- Canonical ready and graceful exit 0. Both the native run and startup appended no DB errors, warnings or assertions and created no crash reports. The existing error log was retained. The equipment stage redundant binaries, symbols and test object were deleted with a local manifest. The original rollback remains under `fixed/playerbots-2026-11-30/rollback`.
- A real client proposal, instance transfer, completion, leave/requeue and full Raid Finder roster remain separate runtime checks. Queue filling requires the explicit setting and sufficient eligible characters on the configured account.

## Activity loadouts and Mythic+

- Level 110 catalog ceilings are 850 for normal dungeon gear, 925 for the advanced instance profile and 955 for ordinary Mythic+ gear. Mythic+ adds up to two compatible Legion legendaries and the matching artifact. Native uniqueness and realm equip limits still apply. Lower levels retain level-based ceilings.
- Managed sessions start with a fresh inventory view. Their saved inventory is kept in the character database and a normal login still loads it. Activity changes regear out of combat, and the loadout cannot be saved or traded. Bots no longer consume corpse loot.
- The first native catalog run exposed off-hand artifact parents for Protection Warrior, Protection Paladin and Demonology Warlock. The implementation now derives the parent's slot from its inventory type and the child's opposite slot from native ItemChildEquipment. The passing catalog covers all 36 specialization IDs and their paired slots. Resolved test diagnostics are retained under `fixed/playerbots-2026-11-30/artifact-parent-slot`.
- Canonical worldserver SHA-256 `3bdc001eef8bf7f80d8b22e51daec75fabfa3d00a72c0d32a6a0655b14e2fac0` matched the staged link. The clean native rerun and canonical ready/shutdown produced no new crashes, DB errors, warnings or assertions. Client display, the actual two-item loadout and a full keystone run are still pending.

## Unranked PvP queues

- An unranked battleground or native 2v2 skirmish queue may fill missing faction slots after real player demand. The native selection must have the requester and sufficient players on both sides. Fillers do not enter an unrelated ongoing match or accept an invitation before the requester has accepted that same instance. Rated, brawl and wargame queues are excluded.
- Managed bots use native queue and transfer handlers, then choose enemies and allies by actual battleground team. Native startup checks passed. The native regression covered initial selection admission, unrelated backfill exclusion and the missing requester guard.
- Canonical worldserver SHA-256 `dc355dd0651a769cbf4c455df55549b05d196d498f94b189f48dcf473c32fc47` matched the staged link. Native execution and canonical startup appended no DB errors, warnings or assertions and produced no crash reports. The runtime has no observed real-player invitation/acceptance or completed PvP match yet.

## Local bot roster

- Confirmed the configured account is the existing `LEGIONBOTAI` account on the Legion MariaDB service. Applied only to the Legion characters schema while both servers were stopped. The 72 added rows provide one character per Legion specialization per faction. Each has a homebind and a race/class pair present in the local character-creation roster. Existing character rows are preserved.
- Ran the SQL twice in a rolled-back transaction before applying. Readback after commit confirmed 72 distinct faction/spec pairs, 12 classes, 72 homebinds and zero online bots. The SQL test appended no server diagnostics.
