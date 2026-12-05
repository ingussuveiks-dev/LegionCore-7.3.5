-- Both client quest markers identify Khadgar's same offer and the same location at Illidari Stand.
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (93337,44137);
UPDATE `quest_template_addon` SET `ExclusiveGroup`=38834 WHERE `ID`=38834 AND `PrevQuestID`=41220 AND `ExclusiveGroup`=0;
UPDATE `quest_template_addon` SET `AllowableClasses`=2048,`ExclusiveGroup`=38834
WHERE `ID`=44137 AND `PrevQuestID`=41220 AND `AllowableClasses`=0 AND `ExclusiveGroup`=0;

-- Keep the existing route for non-Demon Hunters, Kayn players and older characters with neither choice.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (19,0,38834,0,0,8,0,40375,0,0,1,0,'','Into the Fray - no Altruis choice'),
       (19,0,38834,0,1,15,0,2048,0,0,1,0,'','Into the Fray - non-Demon Hunter'),
       (19,0,44137,0,0,8,0,40375,0,0,0,0,'','Into the Fray - actual Altruis choice'),
       (19,0,37653,0,0,8,0,38834,0,0,0,0,'','Demon Souls - ordinary introduction rewarded'),
       (19,0,37653,0,1,8,0,44137,0,0,0,0,'','Demon Souls - Altruis introduction rewarded'),
       (19,0,37658,0,0,8,0,38834,0,0,0,0,'','Reignite the Wards - ordinary introduction rewarded'),
       (19,0,37658,0,1,8,0,44137,0,0,0,0,'','Reignite the Wards - Altruis introduction rewarded');
UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID` IN (37653,37658) AND `PrevQuestID`=38834;

-- The two Legion client POIs place the leaders at the same handoff. The script admits the matching leader on this placement only.
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
SELECT 11039840,101927,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`
FROM `creature` WHERE `guid`=271100 AND `id`=89362 AND `map`=1220 AND `zoneId`=7334 AND `areaId`=7364;
UPDATE `creature_template` SET `ScriptName`='npc_illidari_stand_leader'
WHERE `entry` IN(89362,101927) AND `AIName`='' AND `ScriptName`='';
