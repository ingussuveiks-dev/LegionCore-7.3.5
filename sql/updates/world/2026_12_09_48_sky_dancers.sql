START TRANSACTION;

INSERT INTO conditions
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
     ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, ErrorTextId, ScriptName, Comment)
SELECT 19, 0, 37147, 0, 0, 43, 0, 5, 1, 0, 0, 0, 'condition_draenor_inn_guest', 'Sky Dancers - Taoshi is the daily visitor'
WHERE NOT EXISTS (
    SELECT 1 FROM conditions c
    WHERE c.SourceTypeOrReferenceId = 19 AND c.SourceGroup = 0 AND c.SourceEntry = 37147 AND c.SourceId = 0
      AND c.ElseGroup = 0 AND c.ConditionTypeOrReference = 43 AND c.ConditionTarget = 0
      AND c.ConditionValue1 = 5 AND c.ConditionValue2 = 1 AND c.ConditionValue3 = 0
);

UPDATE quest_template SET ItemDrop1 = 118649, ItemDropQuantity1 = 1 WHERE ID = 37147 AND ItemDrop1 = 0;

UPDATE gameobject_template SET Data30 = Data1 WHERE entry = 237480 AND type = 3 AND Data1 = 56772 AND Data30 = 0;
UPDATE gameobject_loot_template SET Chance = 100
WHERE Entry = 56772 AND Item = 118649 AND QuestRequired = 1 AND LootMode = 1;
-- The original shared-phase spawn, restricted to the native Normal quest mode.
UPDATE gameobject SET spawnMask = 2 WHERE guid = 105691 AND id = 237480 AND map = 1209 AND spawnMask = 262;

COMMIT;
