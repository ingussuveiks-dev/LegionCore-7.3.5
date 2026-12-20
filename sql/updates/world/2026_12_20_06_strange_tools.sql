-- Yanas takes over from Solog at the Alliance dry dock after the plans are learned.
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES (25394113,95002,1473,6719,7706,1,1,'',2182.49,270.14,1.05436,1.57,120);

UPDATE `quest_template`
SET `LogTitle`='Strange Tools', `LogDescription`='Speak with Yanas Seastrike at the dry docks.',
    `QuestDescription`='Our transport plans are ready. Speak to your shipwright, Yanas Seastrike, to continue construction with the tools here at the dry docks.'
WHERE `ID`=39276;

INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (94429,39276);

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
(19,0,39276,0,0,22,0,1473,0,0,0,0,'','Strange Tools is offered by the Lunarfall dry dock Roark'),
(20,0,39276,0,0,22,0,1473,0,0,0,0,'','Strange Tools is turned in at the Lunarfall dry docks');
