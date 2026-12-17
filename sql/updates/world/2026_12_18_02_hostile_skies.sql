-- Hostile Skies and Devastation Below.
UPDATE `creature_template` SET `ScriptName`='npc_nurong_quest' WHERE `entry`=61020;
UPDATE `creature_template` SET `ScriptName`='npc_nurong_cannon', `spell1`=121298 WHERE `entry`=62302;
UPDATE `creature_template` SET `ScriptName`='npc_nurong_fliers' WHERE `entry` IN (62300,62269);
UPDATE `creature_template` SET `ScriptName`='npc_nurong_ground_boss' WHERE `entry`=62270;
UPDATE `creature_template` SET `ScriptName`='npc_nurong_ground_helper' WHERE `entry`=62788;

-- The original receiver also offers the next quest at the canyon floor.
INSERT INTO `creature`
    (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
SELECT 379712,62786,870,5842,6189,1,1,1228,3978,70.3923,3.54,300
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=379712);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=62747 AND `SourceEntry`=121307 AND `ConditionTypeOrReference`=9 AND `ConditionValue1`=30978;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(18,62747,121307,9,30978,'Nurong''s cannon - Hostile Skies in progress');

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_nurong_cannon_pickup','spell_nurong_cannon_aim','spell_nurong_cannon_impact','spell_nurong_cannon_wave');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(121307,'spell_nurong_cannon_pickup'),(121298,'spell_nurong_cannon_aim'),(121299,'spell_nurong_cannon_impact'),(121302,'spell_nurong_cannon_wave');

DELETE FROM `creature_text` WHERE (`CreatureID`=61020 AND `GroupID` BETWEEN 10 AND 12) OR (`CreatureID`=62788 AND `GroupID`=10);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`BroadcastTextID`,`comment`) VALUES
(61020,10,0,'',12,0,100,61954,'Hawkmaster Nurong - Hostile Skies begins'),
(61020,11,0,'',12,0,100,61955,'Hawkmaster Nurong - Voress''thalik arrives'),
(61020,12,0,'',12,0,100,61957,'Hawkmaster Nurong - Voress''thalik shot down'),
(62788,10,0,'',12,0,100,61958,'Hawkmaster Nurong - Wounded carapace');
