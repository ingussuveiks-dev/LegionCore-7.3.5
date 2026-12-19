-- Legendary stones in the autogroup require a positive chance. Keep the existing shipment chest entries.
UPDATE `gameobject_loot_template` SET `Chance`=0.5
WHERE `Entry` IN (233832,235892,236649,236652,236721,236948,237027,237138,237146,237665,238761,239066,239067,239237,239238)
  AND `Item`=115280 AND `Reference`=0 AND `Chance`=0 AND `QuestRequired`=0 AND `LootMode`=1 AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1;

-- Shipment collection uses ordinary loot entries. Gate the stone on the incomplete quest through the native loot condition.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 4, `Entry`, 115280, 0, 0, 9, 0, 35998, 0, 0, 0, 0, '', 'Work-order Abrogator Stone requires active Legacy of the Sorcerer Kings'
FROM `gameobject_loot_template`
WHERE `Entry` IN (233832,235892,236649,236652,236721,236948,237027,237138,237146,237665,238761,239066,239067,239237,239238)
  AND `Item`=115280 AND `Reference`=0 AND `Chance`=0.5 AND `QuestRequired`=0 AND `LootMode`=1 AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1;
