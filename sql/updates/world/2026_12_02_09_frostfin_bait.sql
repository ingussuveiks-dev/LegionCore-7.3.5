-- The original bait has a native Sunken Boat focus and sends event 16103.
START TRANSACTION;

INSERT IGNORE INTO `event_scripts` (`id`,`delay`,`command`,`datalong`,`datalong2`,`dataint`,`x`,`y`,`z`,`o`)
VALUES (16103,0,10,24500,300000,0,2321.083740,-5260.119629,221.108795,0.248830);

UPDATE `creature_template` SET `AIName`='SmartAI'
WHERE `entry`=24500 AND `AIName`='' AND `ScriptName`='';

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
(17,0,43955,0,0,9,0,11410,0,0,0,0,'','Fresh Barbfish Bait requires the active quest'),
(17,0,43955,0,0,29,0,24500,50,0,1,0,'','Only one living Frostfin may be at the original lake encounter');

COMMIT;
