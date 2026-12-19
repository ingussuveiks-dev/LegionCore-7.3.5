-- The original Nar'shola Terrace departure is shared by the two faction quests.
UPDATE `creature_template` SET `npcflag`=`npcflag`|16777216 WHERE `entry`=48901;
INSERT IGNORE INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES (48901,86358,1,0);

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(18,48901,86358,0,0,9,0,25892,0,0,0,0,'','Alliance Losing Ground participant can take the seahorse'),
(18,48901,86358,0,1,9,0,25967,0,0,0,0,'','Horde Losing Ground participant can take the seahorse'),
(18,48901,86358,0,2,28,0,25892,0,0,0,0,'','Alliance participant can repeat the ride before turn-in'),
(18,48901,86358,0,3,28,0,25967,0,0,0,0,'','Horde participant can repeat the ride before turn-in');

-- Historical vehicle 239 is absent from the extracted Legion Vehicle table.
-- Vehicle 1178 has seat 8687 for the passenger on the controlled route.
UPDATE `creature_template` SET `VehicleId`=1178,`ScriptName`='npc_vashjir_losing_ground_seahorse'
WHERE `entry`=48908 AND `VehicleId`=0 AND `ScriptName`='';
