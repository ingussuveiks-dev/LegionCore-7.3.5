-- Restore the rare one-rune bonus on the fifteen existing shipment loot entries.
UPDATE `gameobject_loot_template` SET `Chance`=0.5
WHERE `Entry` IN (233832,235892,236649,236652,236721,236948,237027,237138,237146,237665,238761,239066,239067,239237,239238)
  AND `Item`=115510 AND `Reference`=0 AND `Chance`=0 AND `QuestRequired`=0 AND `LootMode`=1 AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1;

-- The native shipment collector checks this loot condition before delivery.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 4, `Entry`, 115510, 0, 0, 9, 0, 36013, 0, 0, 0, 0, '', 'Work-order Elemental Rune requires active Might of the Elemental Lords'
FROM `gameobject_loot_template`
WHERE `Entry` IN (233832,235892,236649,236652,236721,236948,237027,237138,237146,237665,238761,239066,239067,239237,239238)
  AND `Item`=115510 AND `Reference`=0 AND `Chance`=0.5 AND `QuestRequired`=0 AND `LootMode`=1 AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1;
