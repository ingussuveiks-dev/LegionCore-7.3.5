# Maelstrom Gorma Windspeaker duplicate

The client report showed two overlapping Gorma Windspeakers after A Ring Reforged. The live world data had two copies of entry 111739 at the same position in area 7753. Spawn 339807 belongs to the Maelstrom base phase 7606. Spawn 360578 had the same position, orientation and masks with an empty phase ID.

The migration removes spawn 360578 when the matching phased spawn is present. Neither spawn had a spawn-specific path, addon, condition, event, pool, formation or linked respawn. The shared creature template retains its three quest offers and five turn-ins.

Applied on 2026-12-17 with the user’s worldserver stopped. The database reported one removal, one remaining Gorma (339807, phase 7606), three offers and five turn-ins. The exact removed row is archived locally under `build-extractors/bin/Release/fixed/2026-12-17-maelstrom-gorma/rollback/360578.sql`. SHA-256 `F02F4D758754BB95A0ED6BE066F478BFD80708C42834959CEED81BDB8791C3BA`.

The active gameplay workflow used static review and live database readback. The next user-led startup and client visit are pending. The deployment did not start a separate server or run an automated gameplay check.
