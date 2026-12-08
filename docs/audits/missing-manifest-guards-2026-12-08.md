# The Missing Manifest (39278) shipment guards

The four Blackfuse Company creature templates had no world spawns, neutral factions, placeholder level 1 and no combat script. The shipment itself already worked after `e302e8b5a`. This update deploys the existing guards at level 100 using their original creature health multipliers and the existing swim capability. It preserves manual looting and turn-in for both factions. A guard death cannot replace the shipment or advance the quest.

| Actor | Source pin in Nagrand | Map position |
|---|---|---|
| Ghains 95095 | 59.4, 1.2 | 4877.52, 5937.38, −117.600 |
| Vulf 95097 | 59.6, 1.0 | 4885.08, 5926.03, −118.709 |
| Huxto 95098 | 59.4, 1.6 | 4862.38, 5937.38, −115.596 |
| Dollos 95100 | 59.8, 1.2 | 4877.52, 5914.68, −123.628 |

Coordinates use the published NPC pins, 26972 zone conversion and native map collision/liquid queries. Facing, respawn timer, initial and repeat cast delays, the Bodyguard field radius and rocket speed/radius were reconstructed. Historical sources record Vulf and Dollos assisting and show that the crate can be reached without killing the guards. The native combat formation still applies its normal distance, visibility and evade checks. No broadcast lines, original movement paths or spell presentation assets were added.

- [Ghains and associated actors](https://www.wowhead.com/npc%3D95095/ghains)
- [Contemporary casting and chest reports](https://www.wowhead.com/quest%3D39278/the-missing-manifest)
- [Contemporary combat and grouping report](https://www.wowdb.com/quests/39278-the-missing-manifest)
- [6.2 spell descriptions](https://www.wowhead.com/news/6-2-ptr-build-19953-bonus-events-hellfire-citadel-pepe-and-weapon-3d-models-247358)
- [Dollos' cast and rocket behavior](https://warcraft.wiki.gg/wiki/Dollos)

Native 26972 catalog inspection confirmed spell effects and durations. Bodyguard 188713 creates field 4513, whose native child 188716 reduces incoming damage by 90%. It applies to friendly units and removes only its own caster's protection on leave or field teardown. Vulf uses cast-time Reckless Rockets 188732 instead of the instant record 188733. Huxto's Mad Bombs 188747 already triggers 188765 periodically. Dollos launches 188773, with field 4517 calling the native damage/knockback 188777 once on enemy contact. Dollos and Vulf also use Shoot 188734.

The isolated unfixed run reproduced all four missing guards while completing the chest quest. The repaired test applied the migration twice, loaded actual world spawns and SmartAI, checked native collision/liquid for all positions, then observed all four casts, paired combat initiation in both directions, friendly-only Bodyguard and its removal at field expiry, Mad Bombs periodic aura and damage from the rocket. The chest route still worked while all guards were alive, including failed storage with full bags and a retry. The early probe attempts exposed delayed map relocation and combat reset requirements in the fixture. The passing run used real map relocation processing, with manually controlled positioning and clock progression. Actual client swimming/presentation, timings at different gear levels and projectile pursuit of a moving target remain unverified.

Canonical startup loaded World migration `2026_12_08_56_missing_manifest_guards.sql` as RELEASED with SHA-1 `66795C6788848EB472C694D380A2E23FC1989728`. A read-only live query confirmed the four expected spawn/actor pairs, six SmartAI rows, formation and trigger entries. Worldserver SHA-256 `702D1A78BF0722CCF7C10CFA192EE1E452CDC0319E3192C3242DC952CA757E3C` and bnetserver SHA-256 `A42FA8AE625EF1869CC823B8B2B9DE21A21A3AFBBBDDA61197997C9AF825546E` matched the verified release. Both servers reached readiness and exited gracefully with code 0. No new or changed crash, warning, error, assertion or DBErrors entry was found. Existing diagnostic history was retained.

The local archive `build-extractors/bin/Release/fixed/2026-12-08-missing-manifest-guards/` contains 228 verified diagnostic files. The manifest SHA-256 is `E598D81526A336D98124A8FD9E6FC7B74BDB98FB77B50EC60FE7C7EAFC55CF4D`. Four regenerable probe artifacts were deleted, freeing 161,223,015 bytes.
