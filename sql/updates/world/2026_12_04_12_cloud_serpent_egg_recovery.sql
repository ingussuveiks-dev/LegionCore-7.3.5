-- Choosing the One requires all three Windward Isle assignments.
INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
    `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,30138,0,0,8,0,30135,0,0,0,0,'','Choosing the One requires Beating the Odds'),
    (19,0,30138,0,0,8,0,30136,0,0,0,0,'','Choosing the One requires Empty Nests'),
    (19,0,30138,0,0,8,0,30137,0,0,0,0,'','Choosing the One requires Egg Collection'),
    (19,0,30139,0,0,8,0,30138,0,0,0,0,'','Blue journey requires Choosing the One'),
    (19,0,30140,0,0,8,0,30138,0,0,0,0,'','Green journey requires Choosing the One'),
    (19,0,30141,0,0,8,0,30138,0,0,0,0,'','Yellow journey requires Choosing the One');

UPDATE `quest_template_addon` SET `ExclusiveGroup` = 30139
WHERE `ID` IN (30139,30140,30141) AND `ExclusiveGroup` = 0;

-- Only Tong's old random replacement and its global NPC flag resets are superseded.
DELETE FROM `smart_scripts` WHERE (`entryorguid` = 58225 AND `source_type` = 0 AND
    ((`id` = 0 AND `action_type` = 87) OR (`id` = 1 AND `action_type` = 72) OR
     (`id` IN (2,3) AND `action_type` = 81)))
    OR (`entryorguid` IN (5822500,5822501,5822502) AND `source_type` = 9 AND `id` IN (0,1));

CREATE TEMPORARY TABLE `serpent_egg_recovery_options` (
    `OptionID` SMALLINT UNSIGNED PRIMARY KEY, `QuestID` INT UNSIGNED NOT NULL,
    `SpellID` INT UNSIGNED NOT NULL, `OptionText` VARCHAR(80) NOT NULL
);
INSERT INTO `serpent_egg_recovery_options` VALUES
    (0,30139,110239,'I lost my blue serpent egg.'),
    (1,30140,110238,'I lost my green serpent egg.'),
    (2,30141,110237,'I lost my yellow serpent egg.');

INSERT IGNORE INTO `gossip_menu_option` (`MenuID`,`OptionID`,`OptionNpc`,`OptionText`)
SELECT 58225,`OptionID`,0,`OptionText` FROM `serpent_egg_recovery_options`;

UPDATE `gossip_menu_option` SET `OptionText` = 'I lost my blue serpent egg.'
WHERE `MenuID` = 58225 AND `OptionID` = 0 AND `OptionText` = 'I lost my egg';

INSERT IGNORE INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_chance`,
    `event_param1`,`event_param2`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`)
SELECT 58225,0,`OptionID`,10+`OptionID`,62,100,58225,`OptionID`,85,`SpellID`,2,7,
    'Instructor Tong - use the native replacement spell for the selected egg'
FROM `serpent_egg_recovery_options`;

INSERT IGNORE INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_chance`,
    `action_type`,`target_type`,`comment`)
SELECT 58225,0,10+`OptionID`,0,61,100,72,7,'Instructor Tong - close the replacement dialogue'
FROM `serpent_egg_recovery_options`;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 58225 AND
    `SourceEntry` = 0 AND `SourceId` = 0 AND `ElseGroup` = 0 AND
    ((`ConditionTypeOrReference` = 2 AND `ConditionValue1` IN (78960,78961,78962) AND `ConditionValue3` = 0) OR
     (`ConditionTypeOrReference` IN (8,9) AND `ConditionValue1` IN (30138,30139,30140,30141) AND `Comment` IS NULL));

INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
    `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (-301380,0,0,0,0,36,0,0,0,0,0,0,'','Lost egg replacement requires a living player'),
    (-301380,0,0,0,0,8,0,30138,0,0,0,0,'','Lost egg replacement requires Choosing the One'),
    (-301380,0,0,0,0,2,0,78960,1,1,1,0,'','No green egg in bags or bank'),
    (-301380,0,0,0,0,2,0,78961,1,1,1,0,'','No yellow egg in bags or bank'),
    (-301380,0,0,0,0,2,0,78962,1,1,1,0,'','No blue egg in bags or bank'),
    (-301380,0,0,0,0,8,0,30139,0,0,1,0,'','Blue journey has not been rewarded'),
    (-301380,0,0,0,0,8,0,30140,0,0,1,0,'','Green journey has not been rewarded'),
    (-301380,0,0,0,0,8,0,30141,0,0,1,0,'','Yellow journey has not been rewarded');

-- Use the same admission conditions in the menu and the server-side event.
INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
    `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT sources.`Type`,IF(sources.`Type` = 15,58225,recovery.`OptionID`+1),
    IF(sources.`Type` = 15,recovery.`OptionID`,58225),0,rules.`ElseGroup`,rules.`ConditionType`,0,
    IF(rules.`QuestID` = -1,recovery.`QuestID`,rules.`QuestID`),0,0,0,0,'','Instructor Tong lost egg replacement'
FROM `serpent_egg_recovery_options` AS recovery
CROSS JOIN (SELECT 15 AS `Type` UNION ALL SELECT 22) AS sources
CROSS JOIN (
    SELECT 0 AS `ElseGroup`, -301380 AS `ConditionType`, 0 AS `QuestID`
    UNION ALL SELECT 0,14,30139
    UNION ALL SELECT 0,14,30140
    UNION ALL SELECT 0,14,30141
    UNION ALL SELECT 1,-301380,0
    UNION ALL SELECT 1,9,-1
    UNION ALL SELECT 2,-301380,0
    UNION ALL SELECT 2,28,-1
) AS rules;

DROP TEMPORARY TABLE `serpent_egg_recovery_options`;
