-- Zooti replaces final rings and sells the other 735 variants at Khadgar's tower.
INSERT IGNORE INTO `npc_vendor` (`entry`,`slot`,`item`,`maxcount`,`incrtime`,`ExtendedCost`,`money`,`type`)
VALUES (86949,1,124634,0,0,0,0,1),
       (86949,2,124635,0,0,0,0,1),
       (86949,3,124636,0,0,0,0,1),
       (86949,4,124637,0,0,0,0,1),
       (86949,5,124638,0,0,0,0,1);

-- The native vendor list and purchase handler each check the buyer's own ceremony.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 25,86949,v.`item`,0,gate.`Branch`,gate.`ConditionType`,0,gate.`Value`,0,0,0,0,'',gate.`Comment`
FROM `npc_vendor` v
CROSS JOIN (
    SELECT 0 AS `Branch`,6 AS `ConditionType`,469 AS `Value`,'Zooti final ring: Alliance' AS `Comment`
    UNION ALL SELECT 0,8,37839,'Zooti final ring: Light Be With You rewarded'
    UNION ALL SELECT 1,6,67,'Zooti final ring: Horde'
    UNION ALL SELECT 1,8,37840,'Zooti final ring: Draenor''s Blessing rewarded'
) gate
WHERE v.`entry`=86949 AND v.`item` IN (124634,124635,124636,124637,124638)
    AND v.`type`=1 AND v.`ExtendedCost`=0;
