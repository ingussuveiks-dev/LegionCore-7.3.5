START TRANSACTION;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup` IN (80323,80957)
    AND `SourceEntry`=186635 AND `SourceId`=0 AND `ElseGroup`=0
    AND `ConditionTarget`=0 AND `ConditionTypeOrReference` IN (9,32,35,36);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
    `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
    (18,80323,186635,0,0,9,0,34860,0,0,0,0,'','Iron Horde Shipment - active Horde Supply Recovery'),
    (18,80957,186635,0,0,9,0,34977,0,0,0,0,'','Iron Horde Shipment - active Alliance Supply Recovery'),
    (18,80323,186635,0,0,32,0,16,0,0,0,0,'','Iron Horde Shipment - Horde player interaction'),
    (18,80957,186635,0,0,32,0,16,0,0,0,0,'','Iron Horde Shipment - Alliance player interaction'),
    (18,80323,186635,0,0,36,0,0,0,0,0,0,'','Iron Horde Shipment - living Horde player'),
    (18,80957,186635,0,0,36,0,0,0,0,0,0,'','Iron Horde Shipment - living Alliance player'),
    (18,80323,186635,0,0,35,0,1,5,4,0,0,'','Iron Horde Shipment - Horde interaction distance'),
    (18,80957,186635,0,0,35,0,1,5,4,0,0,'','Iron Horde Shipment - Alliance interaction distance');
COMMIT;
