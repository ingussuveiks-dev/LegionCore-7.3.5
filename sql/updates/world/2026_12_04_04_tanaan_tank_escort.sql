-- The native controller starts after Thaelin's original gossip credits the conversation.
UPDATE `spell_area`
SET `quest_end` = 0, `quest_end_status` = 0
WHERE `spell` = 163388 AND `area` = 7025 AND `autocast` = 1
 AND `quest_start` = 35747 AND `quest_start_status` = 8 AND `quest_end` = 35747 AND `quest_end_status` = 66;

-- Keep Thaelin's vendor option and gate only the offer to operate the tank.
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
    `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
    `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
SELECT 15, 16518, 1, 0, 0, 9, 0, 35747, 0, 0, 0, 0, '', 'Thaelin escort dialogue requires active Taking a Trip to the Top of the Tank'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 16518
    AND `SourceEntry` = 1 AND `SourceId` = 0 AND `ElseGroup` = 0 AND `ConditionTypeOrReference` = 9
    AND `ConditionTarget` = 0 AND `ConditionValue1` = 35747 AND `ConditionValue2` = 0 AND `ConditionValue3` = 0);
