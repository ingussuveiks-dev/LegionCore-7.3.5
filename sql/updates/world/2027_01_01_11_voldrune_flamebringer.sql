-- North of Voldrune, the chained gossip actor calls the 7.3.5 summon 56914.
UPDATE `creature` SET `npcflag`=`npcflag`|1, `unit_flags`=`unit_flags`|256
WHERE `guid`=55133 AND `id`=27292 AND `map`=571;

UPDATE `creature_template` SET `ScriptName`='npc_voldrune_flamebringer' WHERE `entry`=27292;
UPDATE `creature_template` SET `ScriptName`='npc_voldrune_flamebringer', `VehicleId`=50,
    `spell1`=48619, `spell2`=48620, `spell3`=52812 WHERE `entry`=56914;

-- Keep the original entry-targeted vehicle abilities aimed at Thane Torvald Eriksson.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceId`=0 AND `ElseGroup`=0
    AND `ConditionTypeOrReference`=31 AND `ConditionTarget`=0 AND `ConditionValue1`=3 AND `ConditionValue2`=27377 AND `ConditionValue3`=0
    AND ((`SourceEntry`=48620 AND `SourceGroup`=1) OR (`SourceEntry`=52812 AND `SourceGroup` IN (1,2)));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
    `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,48620,0,0,31,0,3,27377,0,0,0,'','Flamebringer - Wing Buffet targets Thane Torvald Eriksson'),
(13,1,52812,0,0,31,0,3,27377,0,0,0,'','Flamebringer - Molten Fury damage targets Thane Torvald Eriksson'),
(13,2,52812,0,0,31,0,3,27377,0,0,0,'','Flamebringer - Molten Fury periodic damage targets Thane Torvald Eriksson');
