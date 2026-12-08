-- Align the Redemption Rise offers and the two native telescope interactions.
START TRANSACTION;

UPDATE `conditions`
SET `ConditionValue1`=34711, `Comment`='One Step Ahead - completed Mage Tower branch'
WHERE `SourceTypeOrReferenceId`=19 AND `SourceGroup`=0 AND `SourceEntry`=36801 AND `SourceId`=0
    AND `ElseGroup`=1 AND `ConditionTypeOrReference`=8 AND `ConditionTarget`=0 AND `ConditionValue1`=34875
    AND `ConditionValue2`=0 AND `ConditionValue3`=0 AND `NegativeCondition`=0;

UPDATE `conditions`
SET `ConditionValue1`=34981, `Comment`='One Step Ahead - completed Armory branch'
WHERE `SourceTypeOrReferenceId`=19 AND `SourceGroup`=0 AND `SourceEntry`=36801 AND `SourceId`=0
    AND `ElseGroup`=0 AND `ConditionTypeOrReference`=8 AND `ConditionTarget`=0 AND `ConditionValue1`=35045
    AND `ConditionValue2`=0 AND `ConditionValue3`=0 AND `NegativeCondition`=0;

UPDATE `quest_template_addon` SET `PrevQuestID`=34087
WHERE `ID` IN (34089,34090) AND `PrevQuestID`=36801;

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,34096,0,0,8,0,34095,0,0,0,0,'','An Eye for a Spy - Iron Them Out rewarded'),
    (19,0,34096,0,0,8,0,34959,0,0,0,0,'','An Eye for a Spy - Dreadpiston rewarded'),
    (18,77335,156010,0,0,35,0,1,5,4,0,0,'','First Observicopter - nearby player'),
    (18,77335,156010,0,0,36,0,0,0,0,0,0,'','First Observicopter - living player'),
    (18,77413,155477,0,0,9,0,34096,0,0,0,0,'','Second Observicopter - active An Eye for a Spy'),
    (18,77413,155477,0,0,35,0,1,5,4,0,0,'','Second Observicopter - nearby player'),
    (18,77413,155477,0,0,36,0,0,0,0,0,0,'','Second Observicopter - living player'),
    (18,77413,156142,0,0,9,0,34096,0,0,0,0,'','Second Observicopter alternate scene - active An Eye for a Spy'),
    (18,77413,156142,0,0,35,0,1,5,4,0,0,'','Second Observicopter alternate scene - nearby player'),
    (18,77413,156142,0,0,36,0,0,0,0,0,0,'','Second Observicopter alternate scene - living player');

DELETE `duplicate` FROM `creature` AS `duplicate` JOIN `creature` AS `original`
ON `original`.`guid`=377221 AND `original`.`id`=`duplicate`.`id` AND `original`.`map`=`duplicate`.`map`
    AND `original`.`position_x`=`duplicate`.`position_x` AND `original`.`position_y`=`duplicate`.`position_y`
    AND `original`.`position_z`=`duplicate`.`position_z` AND `original`.`orientation`=`duplicate`.`orientation`
    AND `original`.`PhaseId`=`duplicate`.`PhaseId` AND `original`.`phaseMask`=`duplicate`.`phaseMask`
WHERE `duplicate`.`guid`=375414 AND `duplicate`.`id`=77413 AND `duplicate`.`map`=1116
    AND `duplicate`.`zoneId`=6662 AND `duplicate`.`areaId`=7132 AND `duplicate`.`PhaseId`='4230';

COMMIT;
