-- Kor'vas 97644 already has the localized option (broadcast 104587).
-- Its review is available only while the leader decision is pending.
INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
     `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`,
     `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES
    (15, 19012, 0, 0, 0, 9, 0, 40373, 0, 0, 0, 0, '', 'Korvas leader choice - A New Direction in progress'),
    (15, 19012, 0, 0, 0, 15, 0, 2048, 0, 0, 0, 0, '', 'Korvas leader choice - Demon Hunter'),
    (15, 19012, 0, 0, 0, 22, 0, 1468, 0, 0, 0, 0, '', 'Korvas leader choice - Vault of the Wardens'),
    (15, 19012, 0, 0, 0, 36, 0, 0, 0, 0, 0, 0, '', 'Korvas leader choice - alive')
ON DUPLICATE KEY UPDATE `Comment` = VALUES(`Comment`);
