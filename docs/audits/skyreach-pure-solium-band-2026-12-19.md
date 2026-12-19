# Skyreach – Spires of the Betrayer (36157)

## Runtime route

The local ring prologue restored in `ad25c3ce1` sends the player to High Sage Viryx (76266, spawn 256816) in Skyreach (1209). The only source for Pure Solium Band (114780) was an ungrouped quest-only corpse row with a 1.315% chance. In the isolated counterfactual the eligible level 98 player defeated Viryx and opened the corpse without finding the band. The WoD route describes bringing back the band from one defeat, including on Normal. Blizzard later retired the ring chain. This repair follows the route already enabled on this project. [WoD 6.2 ring guide](https://www.icy-veins.com/wow/legendary-rings-quest-line) · [Legion pre-expansion notes](https://worldofwarcraft.blizzard.com/en-gb/news/20151961/legion-pre-expansion-patch-notes)

Migration `2026_12_19_21_skyreach_pure_solium_band.sql` corrects that exact row to 100% using the period walkthrough. The original quest-only flag, item count, difficulty mask `7`, ungrouped placement, and encounter remain in use. The original server loot percentage is still undocumented. The archive records the previous local rate of 1.315%.

## Native regression and deployment

`NativeSkyreachPureSoliumBand.cpp` checked the current boss implementation and its original placement with the staged migration applied twice to an isolated temporary loot table. A level 98 Alliance character made the last hit in Normal. A Horde Hunter pet made the last hit in Heroic and both eligible group members looted their own band. A non-quest visitor did not receive a band. The ordinary corpse open and loot handlers rejected a full backpack, then accepted the same loot request after space was cleared. Repeated requests did not grant another item. Native Khadgar turn-in consumed the band and opened quest 35989 with package 607 in both modes. Playing and rewarding 35989 remains a separate check.

The retained baseline and repaired runs were `skyreach-solium-baseline-r6` and `skyreach-solium-fixed-r6`. Earlier fixed runs identified fixture issues with personal versus shared loot, group registration, and the synthetic player range in `ObjectAccessor`. The retained fixture uses the live object lookup path and requires the actual corpse loot window to open. The isolated character schema was checked for real characters in the test range, then its six synthetic reward records were removed and the owned database exited with status 0.

The canonical build reached readiness, applied the migration as `RELEASED` with updater hash `187E1517EF71FA3A2A48149115B20A533F8BEC99`, and shut down with exit 0. Readback confirmed the complete loot row and the original encounter scripts. The canonical executable SHA-256 was `2A021ED82DCF5E0EC0E4FFED6ADF5C55D61201CEEBB5FF48E2193E450B6D9AB2`. The passing probes and canonical run added no crash, DB error, server warning or assertion. The pre-existing mixed database log still has SHA-256 `CA9B56AFAE3229E47F3C294451B432A77F615D5FEB23F9D722B6F9A486E27DBC`.

Archived 185 diagnostic and data receipts under `build-extractors/bin/Release/fixed/2026-12-18-skyreach-solium-band/`. Manifest SHA-256 `7DA0A04DC712E684EA2C4BC25631B3FC84841F6A82AD7FF1FD06E3E3E38D3001`. Removed four temporary probe build files totaling 202,896,691 bytes. Deletion manifest SHA-256 `FDA7AE1B00CEDB8992AF30ED7EF1C35440B3C106E9B8FA921EF148952CC540C8`.

Actual client travel, boss combat and loot presentation, Mythic traversal, direct-offer history, and the rest of the ring chain remain open.
