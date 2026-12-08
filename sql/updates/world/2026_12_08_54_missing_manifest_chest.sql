-- The recovered 26972 quest point is in the Zangar Sea beside the wreck.
INSERT INTO `gameobject`
    (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`,
     `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`,
     `spawntimesecs`, `animprogress`, `state`, `isActive`, `personal_size`, `AiID`)
SELECT 25392780, 243345, 1116, 6755, 7255, 1, 1, '',
       4880, 5939, -117.53, 0, 0, 0, 0, 1, 300, 255, 1, 0, 0, 0
FROM `gameobject_template`
WHERE `entry`=243345 AND NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid`=25392780 OR `id`=243345);

INSERT IGNORE INTO `gameobject_loot_template`
    (`Entry`, `Item`, `Currency`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`)
VALUES (243345, 128027, 0, 0, 100, 1, 1, 0, 1, 1, 'Black Market Shipment');
