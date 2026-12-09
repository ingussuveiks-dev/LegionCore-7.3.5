START TRANSACTION;

INSERT INTO conditions
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
     ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, ErrorTextId, ScriptName, Comment)
SELECT 19, 0, 37179, 0, 0, 43, 0, 5, 1, 0, 0, 0, 'condition_draenor_inn_guest', 'Millhouse visits an active level 2 or 3 inn'
WHERE NOT EXISTS (
    SELECT 1 FROM conditions c
    WHERE c.SourceTypeOrReferenceId = 19 AND c.SourceGroup = 0 AND c.SourceEntry = 37179 AND c.SourceId = 0
      AND c.ElseGroup = 0 AND c.ConditionTypeOrReference = 43 AND c.ConditionTarget = 0
      AND c.ConditionValue1 = 5 AND c.ConditionValue2 = 1 AND c.ConditionValue3 = 0
);

UPDATE quest_template SET ItemDrop1 = 118645, ItemDropQuantity1 = 1 WHERE ID = 37179 AND ItemDrop1 = 0;
UPDATE gameobject_template SET Data30 = Data1 WHERE entry = 237476 AND type = 3 AND Data1 = 56768 AND Data30 = 0;
UPDATE gameobject_loot_template SET Chance = 100
WHERE Entry = 56768 AND Item = 118645 AND QuestRequired = 1 AND LootMode = 6;
UPDATE gameobject SET spawnMask = 8388612
WHERE guid = 105277 AND id = 237476 AND map = 1358 AND spawnMask = 524550;

COMMIT;
