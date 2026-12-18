UPDATE `creature_template` SET `ScriptName` = 'npc_warlord_council_giver'
WHERE `entry` IN (83051,83052) AND `ScriptName` = '';

UPDATE `creature_template` SET `ScriptName` = 'npc_warlord_council_rescuer'
WHERE `entry` IN (83053,83054) AND `ScriptName` = '';

-- The faction-specific rescuers wait by the opened cage in the meeting hall.
INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`,
 `orientation`, `npcflag`, `spawntimesecs`) VALUES
 (19616933, 83053, 1116, 6755, 7296, 3521.3, 6936.5, 28.19, 5.75, 3, 180),
 (19616934, 83054, 1116, 6755, 7296, 3521.3, 6936.5, 28.19, 5.75, 3, 180)
ON DUPLICATE KEY UPDATE `guid` = `creature`.`guid`;

UPDATE `spell_scene`
SET `ScriptName` = 'scene_warlord_council'
WHERE `SceneScriptPackageID` = 969 AND `MiscValue` = 819 AND COALESCE(`ScriptName`, '') = '';
