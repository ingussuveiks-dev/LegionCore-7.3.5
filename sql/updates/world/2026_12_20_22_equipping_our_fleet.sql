-- The original replacement quests lead to their own faction's equipment specialist.
UPDATE `quest_template` SET `RewardNextQuest`=39666 WHERE `ID`=39655 AND `RewardNextQuest`=39675;
UPDATE `quest_template_addon` SET `PrevQuestID`=39655 WHERE `ID`=39666 AND `PrevQuestID`=0;
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (93822,39666),(94789,39675);

-- Use the original faction vendors and the 7.3.5 quest POIs on the instanced docks.
UPDATE `creature_template` SET `ScriptName`='npc_draenor_naval_equipment_specialist',`npcflag`=(`npcflag` | 1)
WHERE `entry` IN (93812,94801) AND `ScriptName`='' AND `AIName`='';

INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(25394139,93812,1473,7706,7706,1,1,2168,329,1.85487,3.73,300),
(25394140,94801,1474,7703,7703,1,1,5331,4955,3.24671,5.92,300);

UPDATE `quest_template` AS `quest`
JOIN `quest_template_locale` AS `english` ON `english`.`ID`=`quest`.`ID` AND `english`.`locale`='enUS'
SET `quest`.`LogTitle`=COALESCE(`quest`.`LogTitle`,`english`.`LogTitle`),
    `quest`.`LogDescription`=COALESCE(`quest`.`LogDescription`,`english`.`LogDescription`),
    `quest`.`QuestDescription`=COALESCE(`quest`.`QuestDescription`,`english`.`QuestDescription`)
WHERE `quest`.`ID` IN (39666,39675) AND `english`.`LogTitle`<>'';

UPDATE `quest_objectives` AS `objective`
JOIN `quest_objectives_locale` AS `english` ON `english`.`ID`=`objective`.`ID` AND `english`.`locale`='enUS'
SET `objective`.`Description`=`english`.`Description`
WHERE `objective`.`ID` IN (279804,279815,279823,279824) AND `objective`.`Description` IS NULL AND `english`.`Description`<>'';

-- Both of these objectives collect the same blueprint item.
UPDATE `quest_objectives` AS `objective`
JOIN `quest_objectives_locale` AS `english` ON `english`.`ID`=279815 AND `english`.`locale`='enUS'
SET `objective`.`Description`=`english`.`Description`
WHERE `objective`.`ID`=279824 AND `objective`.`ObjectID`=128274 AND `objective`.`Description` IS NULL AND `english`.`Description`<>'';
