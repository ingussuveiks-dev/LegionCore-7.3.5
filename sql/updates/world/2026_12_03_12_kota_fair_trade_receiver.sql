-- Restore Nephew Burrberry at the original Kota Kon lair placement.
-- Keep the existing Kota Basecamp spawn and the shared NPC quest relations.
INSERT INTO `creature`
    (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`,
        `orientation`, `spawntimesecs`)
SELECT 480456, 60679, 870, 5841, 6156, 1, 1, 2456.54, 2502.98, 742.296, 5.06078, 300
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `id` = 60679 AND `map` = 870 AND `areaId` = 6156)
ON DUPLICATE KEY UPDATE `guid` = `guid`;

-- The original quest checks the carried bundle and the physical receiver.
-- Its objective list has no exploration event to satisfy the stray flag.
UPDATE `quest_template_addon` SET `SpecialFlags` = 0
WHERE `ID` = 30746 AND `SpecialFlags` = 2 AND `PrevQuestID` = 30744
  AND EXISTS (SELECT 1 FROM `creature` WHERE `id` = 60679 AND `map` = 870 AND `areaId` = 6156);
