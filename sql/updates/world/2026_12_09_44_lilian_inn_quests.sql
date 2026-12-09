START TRANSACTION;

INSERT INTO conditions
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
     ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, ErrorTextId, ScriptName, Comment)
SELECT 19, 0, q.ID, 0, 0, 43, 0, 5, 1, 0, 0, 0, 'condition_draenor_inn_guest', q.Comment
FROM (
    SELECT 37156 AS ID, 'The Soulcutter - Lilian is the daily visitor' AS Comment
    UNION ALL SELECT 37232, 'Soulcarver Voss - Lilian is the daily visitor'
) q
WHERE NOT EXISTS (
    SELECT 1 FROM conditions c
    WHERE c.SourceTypeOrReferenceId = 19 AND c.SourceGroup = 0 AND c.SourceEntry = q.ID AND c.SourceId = 0
      AND c.ElseGroup = 0 AND c.ConditionTypeOrReference = 43 AND c.ConditionTarget = 0
      AND c.ConditionValue1 = 5 AND c.ConditionValue2 = 1 AND c.ConditionValue3 = 0
);

UPDATE quest_template_addon SET PrevQuestID = 37156 WHERE ID = 37232 AND PrevQuestID = 0;
UPDATE quest_template SET ItemDrop1 = 118619, ItemDropQuantity1 = 1
WHERE ID IN (37156, 37232) AND ItemDrop1 = 0;

UPDATE gameobject_template SET Data30 = Data1 WHERE entry = 237464 AND type = 3 AND Data1 = 56756 AND Data30 = 0;
UPDATE gameobject_loot_template SET Chance = 100
WHERE Entry = 56756 AND Item = 118619 AND QuestRequired = 1 AND LootMode = 6;
UPDATE gameobject SET spawnMask = 8388612
WHERE guid = 25680018 AND id = 237464 AND map = 1182 AND spawnMask = 8388870;

COMMIT;
