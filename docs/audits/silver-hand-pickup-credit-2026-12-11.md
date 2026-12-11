# The Silver Hand pickup scene and finale credit

## Client report

The player reached the final stage of scenario 1092, looted item 128823 from the altar and saw the pickup scene. They confirmed the hammer went into their bags and that they equipped it manually. The screenshot still showed `0/1 Claim the Silver Hand` with the hammer equipped. The report confirms genuine item acquisition in this attempt. Final credit, the collapse scene and actual return remain pending a client retest.

## Scene completion

The live database binds pickup scene 1267/package 1618 to `scene_silver_hand_pickup` with playback flags 21 and no custom duration. Build 26972's pickup aura 211838 is finite and expires after 9 seconds. The common scene handler canceled and erased the active instance on expiry. A later client completion then had no instance to acknowledge, so the existing script could miss its native 211842 cast and its scenario event 50966. The same ordering had already been repaired for the finite Warrior pickup scenes. There was no packet capture for this Paladin run, so the exact ordering of the user's scene messages was not observed.

The existing expiry path now includes the exact 211838/1267, package 1618, map 1539, Paladin and original playback/duration case. On natural expiry it completes the latest issued active scene before cancellation. The existing scene handler still requires its completed scene, valid quest and actual scenario context and an eligible owned artifact before casting 211842. The native event supplies the objective. Early removal, late duplicate packets, other scenes and the original Warrior predicates keep their existing handling. The existing altar interaction can replay the scene with a legitimately carried hammer when the finale is reachable. No item or character data was edited for the user.

## Release and verification

The isolated Release compiled `SpellAuraEffects.cpp`. The final linker response used the archive containing that replacement object and the existing canonical scripts archive. The installed archive, map and executable matched the staged hashes. Canonical `worldserver.exe` SHA-256 is `A41E5AB5CACD42FDAF77DAA4CB6F35FC4CA7CE52663853111FAF88FAE1F63666`. Promotion occurred after the user stopped the server. Rollback files and link evidence are under `.codex/silver-hand-pickup-credit-2026-12-11/`.

Before promotion the canonical crash directory was empty and DBErrors remained at 14,337 bytes. The separately committed altar migration is eligible for the normal world updater at the next startup. Under the active client workflow, no separate automated, native, regression, PE or agent-owned startup test was run. The user's client retest is required to establish the in-game result.
