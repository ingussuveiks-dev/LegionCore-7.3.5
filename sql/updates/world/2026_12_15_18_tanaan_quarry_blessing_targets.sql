-- The Fury spells use native destination-area entry targeting. Both water effects share the same targets.
INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
     `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES
    (13, 1, 169095, 0, 0, 31, 0, 3, 80803, 0, 0, 0, '', 'Fury of Wind - liberated Frostwolf prisoner'),
    (13, 1, 169095, 0, 1, 31, 0, 3, 85145, 0, 0, 0, '', 'Fury of Wind - liberated Frostwolf prisoner'),
    (13, 1, 169096, 0, 0, 31, 0, 3, 80803, 0, 0, 0, '', 'Fury of Fire - liberated Frostwolf prisoner'),
    (13, 1, 169096, 0, 1, 31, 0, 3, 85145, 0, 0, 0, '', 'Fury of Fire - liberated Frostwolf prisoner'),
    (13, 1, 169097, 0, 0, 31, 0, 3, 80803, 0, 0, 0, '', 'Fury of Earth - liberated Frostwolf prisoner'),
    (13, 1, 169097, 0, 1, 31, 0, 3, 85145, 0, 0, 0, '', 'Fury of Earth - liberated Frostwolf prisoner'),
    (13, 3, 169098, 0, 0, 31, 0, 3, 80803, 0, 0, 0, '', 'Fury of Water - liberated Frostwolf prisoner'),
    (13, 3, 169098, 0, 1, 31, 0, 3, 85145, 0, 0, 0, '', 'Fury of Water - liberated Frostwolf prisoner')
ON DUPLICATE KEY UPDATE `NegativeCondition` = 0;
