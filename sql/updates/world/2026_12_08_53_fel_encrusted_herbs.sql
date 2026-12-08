-- The two Broken Shore gathering nodes read Treasure 72960 and 73715.
INSERT IGNORE INTO `gameobject_loot_template`
    (`Entry`, `Item`, `Currency`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`)
SELECT node.Data1, loot.Item, loot.Currency, loot.Reference, loot.Chance, loot.QuestRequired,
       loot.LootMode, loot.GroupId, loot.MinCount, loot.MaxCount, loot.Comment
FROM `gameobject_template` AS node
JOIN `gameobject_loot_template` AS loot ON loot.Entry=node.entry
WHERE node.type=50 AND ((node.entry=269278 AND node.Data1=72960) OR (node.entry=269887 AND node.Data1=73715))
  AND loot.Item IN (124101,124102,124103,124104,124124,128304,129135,129136,129137,129138,129140,129141,129142,129143,129278);
