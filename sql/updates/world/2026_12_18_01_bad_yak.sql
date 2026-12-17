-- Bad Yak (30929) belongs at Niuzao Temple. Preserve the existing lakeside Bluesaddle for Pick a Yak.
INSERT INTO `creature`
    (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `curhealth`)
SELECT 379711, 61161, 870, 5842, 6213, 1, 1, 2182.2, 4829.1, 181.951, 5.85, 300, 10883
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=379711);

UPDATE `creature_template` SET `ScriptName`='npc_bad_yak_bluesaddle' WHERE `entry`=61161;
UPDATE `creature_template` SET `ScriptName`='npc_bad_yak_ruthers' WHERE `entry`=61163;
UPDATE `quest_template_addon` SET `PrevQuestID`=30929 WHERE `ID`=30930 AND `PrevQuestID`=0;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=61163 AND `SourceEntry`=119919 AND `ConditionTypeOrReference`=9 AND `ConditionValue1`=30929;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(18,61163,119919,9,30929,'Ruthers - Interact only while Bad Yak is incomplete');

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_bad_yak_stage','spell_bad_yak_reaction','spell_bad_yak_attempt_board');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(119912,'spell_bad_yak_stage'),(119916,'spell_bad_yak_stage'),(119917,'spell_bad_yak_stage'),(119918,'spell_bad_yak_stage'),
(119912,'spell_bad_yak_reaction'),(119916,'spell_bad_yak_reaction'),(119917,'spell_bad_yak_reaction'),(119918,'spell_bad_yak_attempt_board');

DELETE FROM `creature_text` WHERE (`CreatureID`=61161 AND `GroupID` BETWEEN 10 AND 14)
    OR (`CreatureID`=61585 AND `GroupID` IN (10,11)) OR (`CreatureID`=61617 AND `GroupID`=10);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`BroadcastTextID`,`comment`) VALUES
(61161,10,0,'',12,0,100,61108,'Bluesaddle - Bad Yak begins'),
(61161,11,0,'',12,0,100,61110,'Bluesaddle - Try feeding Ruthers'),
(61161,12,0,'',12,0,100,61112,'Bluesaddle - Try nudging Ruthers'),
(61161,13,0,'',12,0,100,61114,'Bluesaddle - Try mounting Ruthers'),
(61161,14,0,'',12,0,100,61116,'Bluesaddle - All four demonstrations complete'),
(61585,10,0,'',12,0,100,61111,'Yak-Keeper Kyana - Feeding demonstration'),
(61585,11,0,'',12,0,100,61113,'Yak-Keeper Kyana - Nudging demonstration'),
(61617,10,0,'',12,0,100,61115,'Cousin Bag-of-Rocks - Mounting demonstration');
