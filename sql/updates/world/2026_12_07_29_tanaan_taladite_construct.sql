START TRANSACTION;

-- Restore the two quest offers and the ruined construct at its quest-map point.
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (94686,39176),(94605,39177);

INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`) VALUES
    (910970,94605,1464,6723,7524,1,1,4353,792,176.394,0);

UPDATE `creature_template` SET `npcflag`=`npcflag` | 1, `ScriptName`='npc_tanaan_ruined_gemcutter'
WHERE `entry`=94605 AND `ScriptName`='';

UPDATE `creature_template` SET `ScriptName`='npc_tanaan_repaired_gemcutter'
WHERE `entry`=94690 AND `ScriptName`='';

-- Both faction breadcrumbs lead to the same neutral Mastery quest.
UPDATE `quest_template_addon` SET `PrevQuestID`=0
WHERE `ID`=39176 AND `PrevQuestID`=39175;

UPDATE `quest_template_addon` SET `RequiredSkillPoints`=1
WHERE `ID` IN (39176,39177) AND `RequiredSkillID`=755 AND `RequiredSkillPoints`=0;

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
    (19,0,39176,0,0,8,0,39175,0,0,0,0,'','Mastery of Taladite - Horde Gems of the Apexis rewarded'),
    (19,0,39176,0,1,8,0,39195,0,0,0,0,'','Mastery of Taladite - Alliance Gems of the Apexis rewarded');

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (187666,'spell_tanaan_gemcutter_repair');

COMMIT;
