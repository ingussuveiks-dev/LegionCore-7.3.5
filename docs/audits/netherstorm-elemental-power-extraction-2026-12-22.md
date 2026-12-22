# Elemental Power Extraction (10226)

Chief Engineer Trep issues the original extractor 28547 after quest 10224. The 26972 item effect 5276 invokes 34520 on a living Warp Aberration 18865 or Sundered Rumbler 18881. Effect 0 marks the elemental and effect 1 increases its health. The original death spell 34525 publishes chest 183933 with a native 120-second lifetime. The local TDB 735.00 world archive supplies one guaranteed quest-only item 28548 in template 20046. The working data used 99.4931% and lacked the cleanup quantity for the five required items.

The original SmartAI phase permitted the death spell to create an unclaimed chest. The repair records the accepted quest attempt when item 28547 really applies the native aura, then invokes the original corpse spell only on a genuine death with a valid tap and attempt. The resulting shared chest admits the extractor user and eligible party members captured at the death. Storage checks the live chest, player, range and accepted attempt again. The native loot template still provides one shared item, and closing the window leaves an unclaimed item available for a valid retry. The migration restores the guaranteed drop and native abandonment cleanup. Arcane Shield, Warp Storm and the Sundered Shard combat rows remain in place.

## Server verification

The expected failing baseline used the real extractor and a pet's finishing blow. A different player with the quest collected the power and retained it after abandonment. The fixture verified the original loot odds before using a deterministic roll for this baseline. The repaired test exercises both original elemental types, a player's and pet's one-hit finishes, an eligible party member's finish, repeat loot requests, a full backpack and retry, partial abandonment, abandoned and dispelled marks, a previously opened chest after reacceptance, storage of all five powers and Trep's native reward. The fixture replays the migration twice and checks the remaining combat rows.

One instrumented attempt showed that the valid mark and tap reached the death hook, where passing the aura effect as the trigger made the corpse cast fail. The final hook dispatches the same ordinary triggered corpse cast used by the original SmartAI. The temporary diagnostics remained separate from the published build.

The final native regression passed with exit code 0. The canonical worldserver SHA-256 is `C892DB5A65558AACE01D56545E04390F9872D49081A37879C06E2BAC0F18251E`. The final linker maps identify the new aura in `zone_netherstorm.obj` and the chest admission in the repaired game objects. The canonical updater applied the migration, the server reached readiness, and the owned process shut down gracefully with exit code 0. Seven live data checks passed for the migration hash, objectives, cleanup, loot, aura, combat rows, quest chain and the two native targets. The final native and canonical checks produced no new crashes or unexplained diagnostics.

The local archive `build-extractors/bin/Release/fixed/2026-12-22-elemental-power-extraction/` contains 277 diagnostic files. The diagnostic manifest SHA-256 is `A6291053F1D5F18DAE6582CAF36C2E88D04DDF23FCD49C9792A0C03986B15F70`. Fourteen temporary or superseded build files totaling 562,917,439 bytes were removed. The deletion manifest SHA-256 is `A4BEBC3934E76ACF98A5D07FB0E81F944CE1E7636DE89195ECC8D06349D20948`. All 214 protected file hashes matched after cleanup, including linker inputs, both servers' working files, the two newest rollback builds and the existing mixed `DBErrors.log`. There were no canonical crash files.

## Client verification

Client checks remain open for the extractor cast and visuals, cache highlight and placement, multiplayer access, the visible five-item count and Trep's turn-in.
