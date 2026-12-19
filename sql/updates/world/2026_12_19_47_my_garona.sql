-- Garona recruits at the same grounded approach after Khadgar receives An Inside Job.
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES (25394106,90237,1116,6662,7391,1,1,'',4164.7,1812.7,121.87,2.95,120);

UPDATE `creature_template` SET `ScriptName`='npc_bladefury_recruit_garona'
WHERE `entry`=90237 AND COALESCE(`AIName`,'')='' AND COALESCE(`ScriptName`,'')='';

INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (90237,37838);
UPDATE `quest_template_addon` SET `PrevQuestID`=37837 WHERE `ID`=37838 AND `PrevQuestID`=0;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (19,0,37838,0,0,8,0,37837,0,0,0,0,'condition_talador_has_garrison','Recruit Garona after An Inside Job with an established Draenor garrison');
