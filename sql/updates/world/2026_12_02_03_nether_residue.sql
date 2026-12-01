-- Mordin's repeatable gathering work is independent of the retired Sunwell introduction.
START TRANSACTION;

UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID`=11875 AND `PrevQuestID`=11550;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
(19,0,11875,0,0,25,0,29354,0,0,0,0,'','Gaining the Advantage - Master Mining'),
(19,0,11875,0,1,25,0,32678,0,0,0,0,'','Gaining the Advantage - Master Skinning'),
(19,0,11875,0,2,25,0,28695,0,0,0,0,'','Gaining the Advantage - Master Herbalism'),
(20,0,11875,0,0,25,0,29354,0,0,0,0,'','Gaining the Advantage marker - Master Mining'),
(20,0,11875,0,1,25,0,32678,0,0,0,0,'','Gaining the Advantage marker - Master Skinning'),
(20,0,11875,0,2,25,0,28695,0,0,0,0,'','Gaining the Advantage marker - Master Herbalism');

-- These original herbs used their object IDs in the loot table, while the
-- 7.3.5 client templates address the loot by Data1. Copy the complete contents.
INSERT IGNORE INTO `gameobject_loot_template`
(`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
SELECT g.`Data1`, l.`Item`, l.`Currency`, l.`Reference`, l.`Chance`, l.`QuestRequired`, l.`LootMode`,
       l.`GroupId`, l.`MinCount`, l.`MaxCount`, l.`Comment`
FROM `gameobject_template` g
JOIN `gameobject_loot_template` l ON l.`Entry`=g.`entry`
WHERE g.`type`=50 AND (g.`entry`,g.`Data1`) IN
    ((181270,51500),(181271,51499),(181275,51502),(181276,18114),(181277,51501),
     (181278,51503),(181279,51505),(181280,51506),(181281,51504));

-- Mining tables already have ordinary ore and gem loot. Keep those rows and
-- bring across only the missing quest drop. Both Rich Adamantite variants
-- share 51303, so use the canonical deposit's original chance and quantity.
INSERT IGNORE INTO `gameobject_loot_template`
(`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
SELECT g.`Data1`, l.`Item`, l.`Currency`, l.`Reference`, l.`Chance`, l.`QuestRequired`, l.`LootMode`,
       l.`GroupId`, l.`MinCount`, l.`MaxCount`, l.`Comment`
FROM `gameobject_template` g
JOIN `gameobject_loot_template` l ON l.`Entry`=g.`entry`
WHERE g.`type`=3 AND (g.`entry`,g.`Data1`) IN ((181555,51301),(181557,51305),(181569,51303))
  AND l.`Item`=35229 AND l.`Currency`=0 AND l.`QuestRequired`=1;

COMMIT;
