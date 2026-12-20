-- The original foremen introduce their faction's dry docks after construction.
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES
(25394109, 93822, 1473, 6719, 7706, 1, 1, '', 2184.72, 379.35, 5.9669, 3.09, 120),
(25394110, 94429, 1473, 6719, 7706, 1, 1, '', 2184.72, 275.50, 0.4875, 1.57, 120),
(25394111, 94789, 1474, 6720, 7703, 1, 1, '', 5327.27, 4962.58, 3.3592, 0.51, 120),
(25394112, 94429, 1474, 6720, 7703, 1, 1, '', 5410.85, 5017.62, 3.1248, 3.72, 120);

UPDATE `quest_template`
SET `LogTitle`='Let''s Get To Work', `LogDescription`='Meet Solog Roark at the dry docks.',
    `QuestDescription`='Your shipyard is ready. Meet Solog Roark at the dry docks to prepare the first transport.'
WHERE `ID` IN (39082, 39236);

UPDATE `quest_template_addon` SET `PrevQuestID`=38259 WHERE `ID`=39082 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=38574 WHERE `ID`=39236 AND `PrevQuestID`=0;

INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES
(93822,39082),(94789,39236),(94429,39054),(94429,39241);

-- Roark uses the same creature entry at both shipyards. Keep each offer and marker on its own dock.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
(19,0,39082,0,0,22,0,1473,0,0,0,0,'','Alliance dry dock introduction requires Lunarfall Shipyard'),
(19,0,39236,0,0,22,0,1474,0,0,0,0,'','Horde dry dock introduction requires Frostwall Shipyard'),
(19,0,39054,0,0,22,0,1473,0,0,0,0,'','Alliance transport blueprint is offered at Lunarfall Shipyard'),
(19,0,39241,0,0,22,0,1474,0,0,0,0,'','Horde transport blueprint is offered at Frostwall Shipyard'),
(20,0,39082,0,0,22,0,1473,0,0,0,0,'','Alliance dry dock introduction marker belongs at Lunarfall Shipyard'),
(20,0,39236,0,0,22,0,1474,0,0,0,0,'','Horde dry dock introduction marker belongs at Frostwall Shipyard'),
(20,0,39054,0,0,22,0,1473,0,0,0,0,'','Alliance transport blueprint marker belongs at Lunarfall Shipyard'),
(20,0,39241,0,0,22,0,1474,0,0,0,0,'','Horde transport blueprint marker belongs at Frostwall Shipyard');
