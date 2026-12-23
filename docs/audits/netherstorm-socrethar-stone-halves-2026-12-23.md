# Socrethar’s stone halves

*Socrethar’s Shadow* (10407, Aldor) and *A Gift for Voren’thal* (10508, Scryers) share two original one-item objectives. Forgemaster Morug 20800 supplies 29624 and Silroth 20801 supplies 29625. The local TDB 735.00 world archive records both as guaranteed quest-only drops. The working tables instead had 92.4869% and 74.8796% rates, allowed unrelated characters to loot the items, and lacked abandonment cleanup for both quests.

The migration restores one guaranteed quest-only half from each original source and registers both items for abandonment cleanup in both branches. The live loot mode, source placement, faction reputation requirements, and follow-up relations are retained.

## Server verification

The private baseline checked the original rates, then forced deterministic loot rolls in temporary tables. It reproduced both items dropping without a quest and remaining after abandonment. Twice applying the migration in private tables produced the intended rates, source records and quantities. The passing native run used the actual placed actors and quest and loot packet handlers. It checked the faction reputation requirement, blocked an unrelated visitor from collecting either half, and collected both through player and pet killing blows. Either half could be taken first. Repeated requests left one item, abandonment removed both, and the original turn-ins consumed both after reacceptance. The original follow-up was available in each branch.

The first fixture run exposed missing adjacent quests in its temporary tables and an assertion that treated any repeated loot-response slot as inventory duplication. The passing fixture loads the linked quest family and checks the actual inventory count after repeating the request. Both final fixture processes and the canonical server exited with code 0. No new crash, warning, assertion or appended `DBErrors.log` entry appeared in the final checks.

The canonical updater applied the migration and readback matched the `RELEASED` SQL SHA-1 `BC51E17C62195074CF06397E82EFBF398F040460`. Live readback also confirmed both sources, both cleanup pairs and the original faction requirements and follow-up IDs. The executable is the previously verified Sharas’dal Release, SHA-256 `27367C7BABA9C53D70C64E6BA8BCDCB2B342E1823F2B527B10E256D95D354C14`.

The joint local archive `build-extractors/bin/Release/fixed/2026-12-23-quest-offline-checks/` contains 161 verified diagnostic files. Thirty-two redundant test files totaling 98,952,344 bytes were removed, and all 199 protected-file hashes matched afterward. Diagnostic and deletion manifest hashes are `B2A25E3E00CB80FD9E95687EFB19ED744B533103F28D15005C246C58B27D153D` and `214429589124C87A8AA49EEDCAEE65CDA5FABD8595417A32883DDA59B502D38F`.

Real client combat, corpse loot windows, group eligibility and traversal of both follow-ups remain open.
