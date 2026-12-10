-- Moonclaw Vale uses the same captured druids and totems as Dark Corruption.
INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
     `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
     `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES
    (18, 95617, 189457, 0, 1, 9, 0, 39393, 0, 0, 0, 0, '', 'Free a Moonclaw Druid during Moonclaw Vale'),
    (18, 97800, 192952, 0, 1, 9, 0, 39393, 0, 0, 0, 0, '', 'Destroy a Nightmare Totem during Moonclaw Vale')
ON DUPLICATE KEY UPDATE `Comment` = VALUES(`Comment`);
