START TRANSACTION;

INSERT INTO conditions
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
     ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, ErrorTextId, ScriptName, Comment)
SELECT 19, 0, guest.QuestID, 0, 0, 43, 0, 5, 1, 0, 0, 0, 'condition_draenor_inn_guest', 'John J. Keeshan is the daily visitor'
FROM (SELECT 37151 AS QuestID UNION ALL SELECT 37209) guest
WHERE NOT EXISTS (
    SELECT 1 FROM conditions c
    WHERE c.SourceTypeOrReferenceId = 19 AND c.SourceGroup = 0 AND c.SourceEntry = guest.QuestID AND c.SourceId = 0
      AND c.ElseGroup = 0 AND c.ConditionTypeOrReference = 43 AND c.ConditionTarget = 0
      AND c.ConditionValue1 = 5 AND c.ConditionValue2 = 1 AND c.ConditionValue3 = 0
);

UPDATE quest_template_addon SET PrevQuestID = 37151 WHERE ID = 37209 AND PrevQuestID = 0;
UPDATE quest_template SET ItemDrop1 = 118653, ItemDropQuantity1 = 1 WHERE ID IN (37151, 37209) AND ItemDrop1 = 0;

UPDATE gameobject_template SET Data30 = Data1 WHERE entry = 237484 AND type = 3 AND Data1 = 56776 AND Data30 = 0;
UPDATE gameobject_loot_template SET Chance = 100
WHERE Entry = 56776 AND Item = 118653 AND QuestRequired = 1 AND LootMode = 7;

-- Vehicle 3571 has one 7.3.5 passenger seat (index 0, VehicleSeat 14215).
UPDATE vehicle_template_accessory AS accessory
JOIN creature_template AS rakun ON rakun.entry = accessory.EntryOrAura AND rakun.VehicleId = 3571
SET accessory.seat_id = 0
WHERE accessory.EntryOrAura = 80004 AND accessory.accessory_entry = 80005 AND accessory.seat_id = 1;

COMMIT;
