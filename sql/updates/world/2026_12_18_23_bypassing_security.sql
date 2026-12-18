-- The original Horde inscription quest chain. Preserve already accepted quests.
UPDATE `quest_template_addon`
SET `RequiredSkillID` = 773, `RequiredSkillPoints` = 1
WHERE `ID` IN (36457, 36475) AND `RequiredSkillID` = 0 AND `RequiredSkillPoints` = 0;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
 `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`,
 `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES
(19, 0, 36457, 0, 0, 6, 0, 67, 0, 0, 0, 0, '', 'Bypassing Security: Horde inscription route'),
(19, 0, 36475, 0, 0, 6, 0, 67, 0, 0, 0, 0, '', 'Stealing the Declaration: Horde inscription route');

-- Only the quest-supplied card uses this spell. The rewarded toy has its own spell.
INSERT IGNORE INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_end`, `autocast`)
VALUES (170755, 6779, 0, 0, 0);

UPDATE `creature_template` SET `ScriptName` = 'npc_bypassing_security_scribe'
WHERE `entry` = 85440 AND `ScriptName` = '';

-- Lower reinforced cage next to the lava pools.
INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`,
 `orientation`, `spawntimesecs`)
VALUES
(19616936, 85440, 1116, 6720, 6779, 5372.94, 3757.63, 119.093, 1.88674, 180)
ON DUPLICATE KEY UPDATE `guid` = `creature`.`guid`;
