-- Aethril reads Treasure 62214. Its gathered items are stored under object 244774.
INSERT IGNORE INTO `gameobject_loot_template`
    (`Entry`, `Item`, `Currency`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`)
SELECT node.Data1, loot.Item, loot.Currency, loot.Reference, loot.Chance, loot.QuestRequired,
       loot.LootMode, loot.GroupId, loot.MinCount, loot.MaxCount, loot.Comment
FROM `gameobject_template` AS node
JOIN `gameobject_loot_template` AS loot ON loot.Entry=node.entry
WHERE node.entry=244774 AND node.type=50 AND node.Data1=62214
  AND loot.Item IN (124101,124124,128304,129117,129128,129131,129135,129284);

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
     `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
     `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
SELECT gate.SourceTypeOrReferenceId, node.Data1, gate.SourceEntry, gate.SourceId, gate.ElseGroup,
       gate.ConditionTypeOrReference, gate.ConditionTarget, gate.ConditionValue1, gate.ConditionValue2, gate.ConditionValue3,
       gate.NegativeCondition, gate.ErrorTextId, gate.ScriptName, gate.Comment
FROM `gameobject_template` AS node
JOIN `conditions` AS gate ON gate.SourceTypeOrReferenceId=4 AND gate.SourceGroup=node.entry
JOIN `gameobject_loot_template` AS loot ON loot.Entry=node.Data1 AND loot.Item=gate.SourceEntry
WHERE node.entry=244774 AND node.type=50 AND node.Data1=62214
  AND gate.SourceEntry IN (129128,129131);
