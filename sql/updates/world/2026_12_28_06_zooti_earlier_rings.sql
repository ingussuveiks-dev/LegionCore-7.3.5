-- Earlier ring offers follow the original quest reward packages 607, 606, 605 and 604.
INSERT IGNORE INTO `npc_vendor` (`entry`,`slot`,`item`,`maxcount`,`incrtime`,`ExtendedCost`,`money`,`type`)
VALUES (86949,6,118290,0,0,0,0,1),
       (86949,7,118291,0,0,0,0,1),
       (86949,8,118292,0,0,0,0,1),
       (86949,9,118293,0,0,0,0,1),
       (86949,10,118294,0,0,0,0,1),
       (86949,11,118295,0,0,0,0,1),
       (86949,12,118296,0,0,0,0,1),
       (86949,13,118297,0,0,0,0,1),
       (86949,14,118298,0,0,0,0,1),
       (86949,15,118299,0,0,0,0,1),
       (86949,16,118300,0,0,0,0,1),
       (86949,17,118301,0,0,0,0,1),
       (86949,18,118302,0,0,0,0,1),
       (86949,19,118303,0,0,0,0,1),
       (86949,20,118304,0,0,0,0,1),
       (86949,21,118305,0,0,0,0,1),
       (86949,22,118306,0,0,0,0,1),
       (86949,23,118307,0,0,0,0,1),
       (86949,24,118308,0,0,0,0,1),
       (86949,25,118309,0,0,0,0,1);

-- Each character retains earlier purchases after the corresponding Khadgar quest has been rewarded.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 25,86949,v.`item`,0,0,8,0,
    CASE
        WHEN v.`item` BETWEEN 118290 AND 118294 THEN 35989
        WHEN v.`item` BETWEEN 118295 AND 118299 THEN 36004
        WHEN v.`item` BETWEEN 118300 AND 118304 THEN 36007
        WHEN v.`item` BETWEEN 118305 AND 118309 THEN 36016
    END,
    0,0,0,0,'','Zooti earlier ring: matching acquisition quest rewarded'
FROM `npc_vendor` v
WHERE v.`entry`=86949 AND v.`item` BETWEEN 118290 AND 118309 AND v.`type`=1 AND v.`ExtendedCost`=0;
