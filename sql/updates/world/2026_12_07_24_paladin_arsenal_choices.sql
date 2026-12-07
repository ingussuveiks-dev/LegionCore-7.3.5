-- Restore Maxwell's second and third 7.3.5 artifact choices and native credit targets.
START TRANSACTION;

CREATE TEMPORARY TABLE `paladin_arsenal_route` (
    `slot` tinyint unsigned PRIMARY KEY, `finale` int unsigned, `start_quest` int unsigned,
    `first_receipt` int unsigned, `second_spell` int unsigned, `third_spell` int unsigned
);
INSERT INTO `paladin_arsenal_route` VALUES
    (0,42120,42231,40410,223840,226350),
    (1,42017,42000,40411,223841,226352),
    (2,38376,42770,40409,223842,226354);

CREATE TEMPORARY TABLE `paladin_arsenal_stage` (
    `step` tinyint unsigned PRIMARY KEY, `quest` int unsigned, `choice` int unsigned,
    `response` int unsigned, `receipt` int unsigned, `display_spell` int unsigned
);
INSERT INTO `paladin_arsenal_stage` VALUES
    (0,44063,283,630,44064,223833), (1,44370,286,639,44371,226346);

INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`)
SELECT 90259,`quest` FROM `paladin_arsenal_stage`
UNION ALL SELECT 90259,`start_quest` FROM `paladin_arsenal_route`;

INSERT IGNORE INTO `quest_objectives`
    (`ID`,`QuestID`,`Type`,`StorageIndex`,`ObjectID`,`Amount`,`Description`,`VerifiedBuild`)
VALUES
    (286205,44063,0,0,112452,1,'Choose a second artifact to pursue',25549),
    (286587,44370,0,0,113747,1,'Choose a third artifact to pursue',25549);

INSERT IGNORE INTO `playerchoice` (`ChoiceId`,`UiTextureKitId`,`Question`,`HideWarboardHeader`,`VerifiedBuild`)
SELECT `choice`, 0, 'Which weapon should we pursue next?', 0, 0 FROM `paladin_arsenal_stage`;

-- Reuse the localized weapon art and descriptions from Maxwell's original frame.
INSERT IGNORE INTO `playerchoice_response`
    (`ChoiceId`,`ResponseId`,`Index`,`ChoiceArtFileId`,`Header`,`Answer`,`Description`,`Confirmation`,`VerifiedBuild`)
SELECT s.`choice`,s.`response`+r.`slot`,r.`slot`,p.`ChoiceArtFileId`,p.`Header`,p.`Answer`,p.`Description`,'',0
FROM `paladin_arsenal_stage` s CROSS JOIN `paladin_arsenal_route` r
JOIN `playerchoice_response` p ON p.`ChoiceId`=235 AND p.`ResponseId`=488+r.`slot`;

INSERT IGNORE INTO `playerchoice_response_locale`
    (`ChoiceId`,`ResponseId`,`locale`,`Header`,`Answer`,`Description`,`Confirmation`,`VerifiedBuild`)
SELECT s.`choice`,s.`response`+r.`slot`,p.`locale`,p.`Header`,p.`Answer`,p.`Description`,'',0
FROM `paladin_arsenal_stage` s CROSS JOIN `paladin_arsenal_route` r
JOIN `playerchoice_response_locale` p ON p.`ChoiceId`=235 AND p.`ResponseId`=488+r.`slot`;

INSERT IGNORE INTO `playerchoice_response_reward` (`ChoiceId`,`ResponseId`,`SpellID`)
SELECT s.`choice`,s.`response`+r.`slot`,IF(s.`step`=0,r.`second_spell`,r.`third_spell`)
FROM `paladin_arsenal_stage` s CROSS JOIN `paladin_arsenal_route` r;

-- The original choice prerequisites remain valid. The selected second/third
-- receipt is an alternative prerequisite, with the corresponding quest turned in.
UPDATE `quest_template_addon` a
CROSS JOIN `paladin_arsenal_stage` s CROSS JOIN `paladin_arsenal_route` r
SET a.`NextQuestID`=r.`start_quest`
WHERE a.`ID`=s.`receipt`+r.`slot` AND a.`NextQuestID`=0;

UPDATE `conditions` c JOIN `paladin_arsenal_route` r ON c.`SourceEntry`=r.`start_quest`
SET c.`Comment`='Paladin arsenal - first selection completed'
WHERE c.`SourceTypeOrReferenceId`=19 AND c.`SourceGroup`=0 AND c.`SourceId`=0 AND c.`ElseGroup`=0
  AND c.`ConditionTypeOrReference`=8 AND c.`ConditionTarget`=0 AND c.`ConditionValue1`=40408 AND c.`NegativeCondition`=0;

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`)
SELECT 19,0,r.`start_quest`,0,0,8,0,r.`first_receipt`,0,0,0,'Paladin arsenal - original chosen quest'
FROM `paladin_arsenal_route` r;

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`)
SELECT 19,0,r.`start_quest`,0,s.`step`+1,8,0,
    CASE p.`kind` WHEN 0 THEN 40408 WHEN 1 THEN s.`quest` ELSE s.`receipt`+r.`slot` END,
    0,0,0,'Paladin arsenal - rewarded additional selection and matching receipt'
FROM `paladin_arsenal_stage` s CROSS JOIN `paladin_arsenal_route` r
CROSS JOIN (SELECT 0 AS `kind` UNION ALL SELECT 1 UNION ALL SELECT 2) p;

INSERT IGNORE INTO `gossip_menu_option`
    (`MenuID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`)
SELECT 20308,`step`+1,0,'I would like to review weapons we might pursue.',102658 FROM `paladin_arsenal_stage`;

-- Accepting the quest and reopening the gossip use the same native choice spell.
INSERT IGNORE INTO `smart_scripts`
    (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_param1`,`event_param2`,
     `action_type`,`action_param1`,`target_type`,`comment`)
SELECT 90259,0,11+s.`step`*2+e.`kind`,0,IF(e.`kind`=0,19,62),
    IF(e.`kind`=0,s.`quest`,20308),IF(e.`kind`=0,0,s.`step`+1),85,s.`display_spell`,7,
    'Paladin arsenal - display the native selection'
FROM `paladin_arsenal_stage` s CROSS JOIN (SELECT 0 AS `kind` UNION ALL SELECT 1) e;

INSERT IGNORE INTO `smart_scripts`
    (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_param1`,`action_type`,`action_param1`,`target_type`,`comment`)
SELECT 90259,0,15+s.`step`*3+r.`slot`,0,20,s.`quest`,7,r.`start_quest`,7,
    'Paladin arsenal - offer the selected acquisition route'
FROM `paladin_arsenal_stage` s CROSS JOIN `paladin_arsenal_route` r;

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`)
SELECT 22,16+s.`step`*3+r.`slot`,90259,0,0,8,0,s.`receipt`+r.`slot`,0,0,0,
    'Paladin arsenal - only offer the selected acquisition route'
FROM `paladin_arsenal_stage` s CROSS JOIN `paladin_arsenal_route` r;

-- Exactly one genuine acquisition unlocks the second choice. Exactly two
-- unlock the third, including characters with two acquisitions predating this repair.
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`)
SELECT a.`source_type`,IF(a.`source_type`=15,20308,0),
    CASE a.`source_type` WHEN 15 THEN s.`step`+1 WHEN 19 THEN s.`quest` ELSE s.`choice` END,
    0,b.`slot`,CASE p.`kind` WHEN 0 THEN 15 WHEN 1 THEN 27 WHEN 5 THEN 9 WHEN 6 THEN 29 ELSE 8 END,0,
    CASE p.`kind` WHEN 0 THEN 2 WHEN 1 THEN 102 WHEN 2 THEN 42844 WHEN 3 THEN 42120
        WHEN 4 THEN 42017 WHEN 5 THEN s.`quest` WHEN 6 THEN 90259 ELSE 38376 END,
    CASE p.`kind` WHEN 1 THEN 3 WHEN 6 THEN 10 ELSE 0 END,0,
    CASE p.`kind` WHEN 3 THEN (b.`slot`<>0) XOR s.`step` WHEN 4 THEN (b.`slot`<>1) XOR s.`step`
        WHEN 7 THEN (b.`slot`<>2) XOR s.`step` ELSE 0 END,
    'Paladin arsenal - class, level, campaign and acquired artifact count'
FROM `paladin_arsenal_stage` s CROSS JOIN `paladin_arsenal_route` b
CROSS JOIN (SELECT 15 AS `source_type` UNION ALL SELECT 19 UNION ALL SELECT 32) a
CROSS JOIN (SELECT 0 AS `kind` UNION ALL SELECT 1 UNION ALL SELECT 2 UNION ALL SELECT 3
    UNION ALL SELECT 4 UNION ALL SELECT 5 UNION ALL SELECT 6 UNION ALL SELECT 7) p
WHERE (p.`kind`<>5 OR a.`source_type`<>19) AND (p.`kind`<>6 OR a.`source_type`=32);

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`)
SELECT 33,0,s.`response`+r.`slot`,0,0,8,0,r.`finale`,0,0,1,
    'Paladin arsenal - exclude the acquired weapon'
FROM `paladin_arsenal_stage` s CROSS JOIN `paladin_arsenal_route` r;

-- Do not reopen the original all-three frame once any acquisition is rewarded.
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`)
SELECT 32,0,235,0,b.`branch`,p.`type`,0,p.`value`,p.`comparison`,0,0,
    'Paladin arsenal - original selection quest is active or rewarded'
FROM (SELECT 0 AS `branch` UNION ALL SELECT 1 UNION ALL SELECT 2) b
CROSS JOIN (SELECT 15 AS `type`,2 AS `value`,0 AS `comparison` UNION ALL SELECT 27,98,3) p
UNION ALL SELECT 32,0,235,0,b.`branch`,b.`type`,0,40408,0,0,0,
    'Paladin arsenal - original selection quest is active or rewarded'
FROM (SELECT 0 AS `branch`,9 AS `type` UNION ALL SELECT 1,28 UNION ALL SELECT 2,8) b
UNION ALL SELECT 32,0,235,0,b.`branch`,8,0,r.`finale`,0,0,1,
    'Paladin arsenal - original selection ends after first acquisition'
FROM `paladin_arsenal_route` r CROSS JOIN (SELECT 0 AS `branch` UNION ALL SELECT 1 UNION ALL SELECT 2) b;

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`)
SELECT 15,19044,0,0,0,8,0,r.`finale`,0,0,1,
    'Paladin arsenal - original selection ends after first acquisition'
FROM `paladin_arsenal_route` r;

DROP TEMPORARY TABLE `paladin_arsenal_stage`, `paladin_arsenal_route`;
COMMIT;
