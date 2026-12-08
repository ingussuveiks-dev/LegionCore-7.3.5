-- The ordinary Foxflower has its own gathering loot. The shared 62227
-- entry belongs to the Flourishing Foxflower world-quest sources.
UPDATE `gameobject_template` AS node
JOIN `gameobject_loot_template` AS herb ON herb.`Entry`=node.`entry` AND herb.`Item`=124103
  AND herb.`Currency`=0 AND herb.`Reference`=0 AND herb.`QuestRequired`=0
SET node.`Data1`=node.`entry`
WHERE node.`entry`=241641 AND node.`type`=50 AND node.`Data0`=29 AND node.`Data1`=62227;

-- Keep the three profession ranks in order. Item-started quests also need
-- the prerequisite when admitted from an older, already looted item.
UPDATE `quest_template_addon`
SET `PrevQuestID`=CASE `ID` WHEN 40025 THEN 40024 WHEN 40028 THEN 40026 END
WHERE `ID` IN (40025,40028) AND `PrevQuestID`=0;

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 4, loot.`Entry`, loot.`Item`, 0, 0, 8, 0,
       CASE loot.`Item` WHEN 129137 THEN 40024 ELSE 40026 END, 0, 0, 0, 0, '',
       'Foxflower quest starter requires the previous rank quest'
FROM `gameobject_loot_template` AS loot
WHERE loot.`Entry`=241641 AND loot.`Currency`=0 AND loot.`Item` IN (129137,129278);
