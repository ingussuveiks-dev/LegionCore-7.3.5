# The Silver Hand camp hippogryph

## Evidence

In the player's successful replay, both scenes played and the collapse spell 211867 moved the player to the camp. The legacy `-211862 → 210360` spell link then sent the player straight to Krasus' Landing as the collapse aura was removed. The player confirmed that this skipped the expected mount.

Live data binds Argent Hippogryph 106421 to native spell-click 211980. Build 26972 shows that spell summoning 106833 with properties 2061, and live template 106833 uses vehicle 4726. The matching client data separates the outgoing bird from the Protection route's 106203/106205. No placement for 106421 or departure spline for 106833 was recovered from the searched live tables, local TrinityCore checkout, matching 2020/2025 world data, TDB 735.00, modern TDB or local Titans and early Legion SQL references.

Phoenix Gaming's Legion recording was inspected from the collapse exit through Dalaran arrival, with frames sampled around 14:45–15:43. It shows the player walking from the exit to the bird by the small tent and fire. The frame at 15:14 identifies NPC 106421 in its tooltip. The player mounts near 13.0/57.4, flies over the lake around 15.0/56.7 at 15:19, then sees the loading screen and reaches Krasus' Landing. WoW-Pro gives the click position as 13.06/57.40. The implementation converts those positions through build 26972 Tirisfal WorldMapArea 20. The height, orientation and spline are reconstructed from the visible route. The spawn uses the local surface height when available and the existing 211867 landing if that surface cannot be resolved. [Legion recording](https://www.youtube.com/watch?v=gy0AYLFRI8A&t=14m45s) · [WoW-Pro route](https://www.wow-pro.com/paladin-artifact-and-class-hall/)

## Return sequence

The completed Holy scenario publishes the camp bird privately for a player who has the genuine weapon objective and the eligible carried artifact. Clicking the exact nearby owned bird selects its position for the native summon. The vehicle uses the established 52391 boarding spell and starts the lake flight only when the actual owner boards seat 0. Failed boarding leaves the camp bird available. The lake endpoint is checked against the actual vehicle position and rider before the existing 210360 return spell runs. A rejected cast sends the vehicle back to the camp for another attempt. The original Dalaran destination and native credit remain owned by 210360. Its existing internal credit-before-teleport ordering is unchanged.

The data update binds the ride AI and owner condition to the original click, then removes only the legacy collapse-to-Dalaran link. The collapse scene and camp exit 211867 remain the way out of the tomb. Client confirmation of visibility, boarding, takeoff, Dalaran arrival and an interrupted or repeated ride remains open. Recovery of a completed instance lost during a server restart remains open. No separate automated or agent-owned gameplay check ran during the user-led artifact sequence.

## Release preparation

Release compilation succeeded after resolving an ambiguous quest constant name. The final linker response and archive member lists identify the replacement `Spell`, `SilverHand` and `instance_silver_hand` objects. The staged worldserver SHA-256 is `B582759E4121ABD1FC084471830BFE99595470C6CAA173186B79E8E27519BB25`. Before promotion the crash directory was empty and DBErrors remained at 14,337 bytes. Four files totaling 607,384,073 bytes from the verified earlier pickup staging copy were retired. Its original rollback, promotion record, link evidence and deletion manifest remain under `.codex/silver-hand-pickup-credit-2026-12-11/`.

## Deployment

On 2026-12-11, after the player stopped the servers, the combined Release build was promoted to `build-extractors/bin/Release`. The final linker inputs select the three return objects and the updated Rogue `SmartAI` object from `ffa35fb86`. The installed worldserver matched the staged SHA-256 `C32EB632B7B58CB838D3B27D300704EFAC6BB3FB48BBC03E2F4D4DFB1C35B175`. The matching SQL was placed in the active world updater directory after binary promotion. The configured database updater applies it at worldserver startup.

The pre-retest snapshot recorded an empty crash directory and a 15,054-byte `DBErrors.log`. The exact copy hashes, rollback and log baseline are retained under `.codex/silver-hand-and-rogue-release-2026-12-11/`. The remaining staging files are retained until startup and client retesting can verify this build. The player's live retest also needs a fresh scenario run because the previous run ended at Dalaran.
