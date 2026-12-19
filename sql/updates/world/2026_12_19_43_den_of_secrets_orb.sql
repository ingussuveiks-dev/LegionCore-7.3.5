-- Restore the Den of Secrets discovery, optional side offer and original orb source.
UPDATE `quest_template_addon` SET `PrevQuestID`=36017 WHERE `ID`=37834 AND `PrevQuestID`=39023;
UPDATE `quest_template_addon` SET `NextQuestID`=0 WHERE `ID`=39023 AND `NextQuestID`=37834;

INSERT IGNORE INTO `eventobject_template` (`entry`,`name`,`radius`,`SpellID`,`ScriptName`)
VALUES (2657,'Den of Secrets discovery',14,180144,'eventobject_den_of_secrets');
INSERT IGNORE INTO `eventobject`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`)
VALUES (400714,2657,1116,6719,7460,1,1,'',1972,-1481,-2.72,0);

UPDATE `gameobject_template` SET `Data1`=240124,`Data10`=1,`ScriptName`='go_den_of_secrets_orb'
WHERE `entry`=240124 AND `type`=3 AND `displayId`=25356 AND `Data0`=1690 AND `Data1`=0 AND `Data8`=37834 AND `Data30`=59818 AND COALESCE(`ScriptName`,'')='';
INSERT IGNORE INTO `gameobject`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
 `orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES (25800024,240124,1116,6719,7460,1,1,'',1836,-1506,-6.50,0,0,0,0,1,15,100,1);

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (180144,'spell_den_of_secrets_discovery');
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,37834,0,0,8,0,36017,0,0,0,0,'','Orb of Dominion: Prisoner of the Mind rewarded'),
(19,0,37835,0,0,9,0,37834,0,0,0,0,'','The Shadow War: active Orb of Dominion'),
(4,240124,122155,0,0,8,0,36017,0,0,0,0,'','Orb of Dominion: Prisoner of the Mind rewarded'),
(4,240124,122155,0,0,41,0,37834,90464,1,0,0,'','Orb of Dominion: real Den of Secrets discovery'),
(4,240124,122155,0,0,2,0,122155,1,1,1,0,'','Orb of Dominion: no second copy in bags or bank');
