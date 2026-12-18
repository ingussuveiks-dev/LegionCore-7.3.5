UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `ScriptName` = 'npc_unleash_hell_rell' WHERE `entry` = 55789;
UPDATE `creature_template` SET `VehicleId` = 2458, `ScriptName` = 'npc_unleash_hell_aircraft' WHERE `entry` = 66295;
UPDATE `creature_template` SET `VehicleId` = 2459, `spell1` = 130396, `ScriptName` = 'npc_unleash_hell_turret' WHERE `entry` = 66299;
UPDATE `creature_template` SET `ScriptName` = 'npc_unleash_hell_parked' WHERE `entry` = 66297;
UPDATE `creature_template` SET `ScriptName` = 'npc_unleash_hell_target' WHERE `entry` IN (66397, 66398, 66435);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 66297 AND `spell_id` = 130323;
DELETE FROM `spell_script_names` WHERE (`spell_id` = 130396 AND `ScriptName` = 'spell_unleash_hell_rocket')
  OR (`spell_id` = 130721 AND `ScriptName` = 'spell_unleash_hell_impact');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
  (130396, 'spell_unleash_hell_rocket'), (130721, 'spell_unleash_hell_impact');

DELETE FROM `gossip_menu_option` WHERE `MenuID` = 31732 AND `OptionID` = 0;
INSERT INTO `gossip_menu_option` (`MenuID`, `OptionID`, `OptionNpc`, `OptionText`, `VerifiedBuild`)
VALUES (31732, 0, 0, 'Take me to the Skyfire.', 26972);

DELETE FROM `spell_target_position` WHERE `id` = 133422;
INSERT INTO `spell_target_position` (`id`, `target_map`, `target_position_x`, `target_position_y`, `target_position_z`, `target_orientation`)
VALUES (133422, 870, -662.0, -1484.5, 130.3, 0);

INSERT INTO `phase_definitions` (`zoneId`, `entry`, `phasemask`, `phaseId`, `PreloadMapID`, `VisibleMapID`, `UiWorldMapAreaID`, `flags`, `comment`)
VALUES (5785, 14, 0, 1740, 0, 0, 0, 16, 'Jade Forest Skyfire Alliance introduction')
ON DUPLICATE KEY UPDATE `phaseId` = 1740, `flags` = 16, `comment` = 'Jade Forest Skyfire Alliance introduction';

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 23 AND `SourceGroup` = 5785 AND `SourceEntry` = 14;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ElseGroup`, `ConditionTypeOrReference`,
                          `ConditionTarget`, `ConditionValue1`, `NegativeCondition`, `Comment`) VALUES
  (23, 5785, 14, 0, 9, 0, 29548, 0, 'Show the Skyfire while The Mission is active'),
  (23, 5785, 14, 1, 28, 0, 29548, 0, 'Show the Skyfire while The Mission is ready to turn in'),
  (23, 5785, 14, 2, 8, 0, 29548, 0, 'Keep the flight deck until Touching Ground is finished'),
  (23, 5785, 14, 2, 8, 0, 31733, 1, 'Hide the flight deck after Touching Ground');

INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `PhaseId`, `position_x`, `position_y`, `position_z`,
                          `orientation`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
  (19616920, 210210, 870, 5785, 5853, '1740', -664.672, -1483.3, 109.408, 0, 1, 180, 255, 1)
ON DUPLICATE KEY UPDATE `guid` = `gameobject`.`guid`;

INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `PhaseId`, `position_x`, `position_y`, `position_z`,
                        `orientation`, `npcflag`, `spawntimesecs`) VALUES
  (19616920, 66292, 870, 5785, 5853, '1740', -664.672, -1483.3, 130.2, 2.83811, 3, 180),
  (19616921, 66297, 870, 5785, 5853, '1740', -653.568, -1482.47, 130.202, 5.09636, 16777216, 180),
  (19616922, 54615, 870, 5785, 5853, '1740', -655.898, -1483.83, 130.203, 2.93827, 1, 180)
ON DUPLICATE KEY UPDATE `guid` = `creature`.`guid`;
