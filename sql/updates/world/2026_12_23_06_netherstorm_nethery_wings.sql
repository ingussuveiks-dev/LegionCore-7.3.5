-- Restore the Phase Disruptor's native focus around the Ultris flight path.
START TRANSACTION;
SET @nethery_wings := (
    EXISTS (SELECT 1 FROM `quest_template` WHERE `ID`=10438 AND `StartItem`=29778)
    AND EXISTS (SELECT 1 FROM `quest_objectives` WHERE `QuestID`=10438 AND `Type`=0 AND `ObjectID`=20899 AND `Amount`=1)
    AND EXISTS (SELECT 1 FROM `gameobject_template` WHERE `entry`=184643 AND `type`=8 AND `Data0`=1421 AND `Data1`=50)
    AND NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `id`=184643 OR `guid` IN (420638,420639,420640,420641))
    AND EXISTS (SELECT 1 FROM `creature` WHERE `guid`=27266 AND `id`=20899 AND `map`=530)
    AND EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=20899 AND `AIName`='SmartAI' AND `ScriptName`='' AND `RegenHealth`=1)
    AND (SELECT COUNT(*)=1 AND SUM(`entryorguid`=20899 AND `id`=0 AND `link`=0 AND `event_type`=11 AND
        `action_type`=11 AND `action_param1`=35242 AND `target_type`=0)=1
        FROM `smart_scripts` WHERE `entryorguid` IN (20899,-27266) AND `source_type`=0)
    AND (SELECT COUNT(*)=1 AND SUM(`SourceTypeOrReferenceId`=13 AND `SourceGroup`=3 AND
        `ConditionTypeOrReference`=31 AND `ConditionValue1`=3 AND `ConditionValue2`=20899)=1
        FROM `conditions` WHERE `SourceEntry`=35734 AND `SourceTypeOrReferenceId` IN (13,17))
);

INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
    `position_x`,`position_y`,`position_z`,`orientation`,`rotation3`,`spawntimesecs`,`state`)
SELECT 420638,184643,530,3523,3736,1,1,'',3964.10376,2008.44445,383.94104,0.176697,1,180,1 WHERE @nethery_wings=1
UNION ALL SELECT 420639,184643,530,3523,3736,1,1,'',3930.18457,2038.26062,383.50134,1.720004,1,180,1 WHERE @nethery_wings=1
UNION ALL SELECT 420640,184643,530,3523,3736,1,1,'',3902.93530,1996.42260,383.64352,3.275094,1,180,1 WHERE @nethery_wings=1
UNION ALL SELECT 420641,184643,530,3523,3736,1,1,'',3942.99975,1970.09973,383.32125,5.105074,1,180,1 WHERE @nethery_wings=1;

UPDATE `smart_scripts` SET `target_type`=1 WHERE @nethery_wings=1 AND `entryorguid`=20899 AND `source_type`=0 AND `id`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_chance`,`action_type`,`action_param1`,`target_type`,`comment`)
SELECT 20899,0,1,2,25,100,102,0,1,'Void Conduit - On Reset - Disable Health Regeneration' WHERE @nethery_wings=1
UNION ALL SELECT 20899,0,2,0,61,100,8,0,1,'Void Conduit - On Linked Reset - Set Passive' WHERE @nethery_wings=1;

INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
    `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
    `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 17,0,35734,0,0,9,0,10438,0,0,0,0,'','Phase Disruptor requires active On Nethery Wings' WHERE @nethery_wings=1;

SET @nethery_wings := NULL;
COMMIT;
