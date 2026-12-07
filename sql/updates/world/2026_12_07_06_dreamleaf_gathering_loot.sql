-- The healthy Dreamleaf gathering node reads Treasure 62218, not its object entry.
-- Leave Blight-Infested Dreamleaf on the corrupted node and creature sources.
INSERT IGNORE INTO `gameobject_loot_template`
    (`Entry`, `Item`, `Currency`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`)
SELECT node.Data1, loot.Item, loot.Currency, loot.Reference, loot.Chance, loot.QuestRequired,
       loot.LootMode, loot.GroupId, loot.MinCount, loot.MaxCount, loot.Comment
FROM `gameobject_template` AS node
JOIN `gameobject_loot_template` AS loot ON loot.Entry=node.entry
WHERE node.entry=244775 AND node.type=50 AND node.Data1=62218
  AND loot.Item IN (124102,124124,128304,129118,129136,129141,129150,129285);

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
     `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
     `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
SELECT `SourceTypeOrReferenceId`, 62218, `SourceEntry`, `SourceId`, `ElseGroup`,
       `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
       `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`
FROM `conditions`
WHERE `SourceTypeOrReferenceId`=4 AND `SourceGroup`=244775 AND `SourceEntry`=129150;
