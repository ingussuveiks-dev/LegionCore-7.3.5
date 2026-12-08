-- The original Suramar Starlight Rose uses Treasure 62237. Preserve its native
-- ordinary loot, Ancient Mana, Rosedust, quest starters and all original odds.
INSERT IGNORE INTO `gameobject_loot_template`
    (`Entry`, `Item`, `Currency`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`)
SELECT rose.Data1, loot.Item, loot.Currency, loot.Reference, loot.Chance, loot.QuestRequired,
       loot.LootMode, loot.GroupId, loot.MinCount, loot.MaxCount, loot.Comment
FROM `gameobject_template` AS rose
JOIN `gameobject_loot_template` AS loot ON loot.Entry=rose.entry
WHERE rose.entry=244778 AND rose.type=50 AND rose.Data1=62237
  AND ((loot.Item=0 AND loot.Currency=1155)
       OR (loot.Currency=0 AND loot.Item IN (124105,124124,129121,129140,129143,129158,129288)));
