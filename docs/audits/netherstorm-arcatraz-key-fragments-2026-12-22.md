# How to Break Into the Arcatraz (10704)

A'dal offers the quest after *Special Delivery to Shattrath City* 10280. The quest requires the Bottom Shard 31085 from Warp Splinter in the Botanica and the Top Shard 31086 from Pathaleon in the Mechanar. The TDB 735.00 world archive guarantees the original quest-only drops. The working spawn rows use each original boss entry in both difficulties, and the live loot rows use mask 3. Their rates were 4.042% and 4.3907%, and the quest had no native cleanup metadata for either fragment.

The migration restores one guaranteed quest-only item from each boss, retaining the live difficulty mask. The two quest item fields describe removal of the actual fragments on abandonment.

## Server verification

The baseline checked the original rates before making both rolls deterministic in private tables. In the native Normal and Heroic instances, legitimate loot remained in the player's bags after the quest was abandoned. The repaired test ran the real Warp Splinter and Pathaleon scripts in each difficulty. Both dungeons rejected the fragment for a character without the quest. Player and pet final blows left the item on the appropriate corpse, where one item could be taken once. Either fragment could be taken first. The second allowed completion, abandonment removed both fragments, and A'dal consumed both at the native turn-in after reacceptance. The baseline and repaired runs had no new crash reports or unexplained diagnostics.

The canonical Release applied the migration, reached readiness and shut down with exit code 0. Live readback verified its `RELEASED` hash, the guaranteed drops from the original boss spawns with the existing difficulty mask, both cleanup quantities and the prerequisite and quest relations at A'dal. Startup and the final readback had no new crashes, warnings, assertions or additions to `DBErrors.log`.

The native test evidence was archived and its generated executable, object and map were removed. The joint cleanup records are in `build-extractors/bin/Release/fixed/2026-12-22-culuthas-arcatraz-key/`.

## Harbinger of Doom

The local Legion TDB 735.00 `disables` table explicitly marks 10882 as deprecated, and TDB 1210.26091 carries the same record. Live readback found the quest's unavailable flag `0x4000`, A'dal's end relation, and one kill objective for Harbinger Skyriss 20912. There is no live start relation. Its addon records 10704 as a prerequisite, while 10704's next-quest field is zero. These records establish that the Legion audit should leave this deprecated quest outside the playable key chain. This audit added no offer or other data for 10882.

## Client verification

Botanica and Mechanar combat, dungeon traversal, both corpse loot windows, group eligibility and A'dal's turn-in still need client verification.
