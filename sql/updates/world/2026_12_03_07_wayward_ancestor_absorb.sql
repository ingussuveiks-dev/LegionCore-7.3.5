START TRANSACTION;

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`)
VALUES (104596, 'spell_wayward_ancestor_absorb');

-- Both checks are part of the original explicit-target alternative (ElseGroup 0).
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
        `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES (17, 0, 104596, 0, 0, 9, 0, 29752, 0, 0, 0, 0, '', 'Staff of Pei-Zhi - caster has The Wayward Dead');

COMMIT;
