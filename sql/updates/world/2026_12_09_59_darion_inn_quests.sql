START TRANSACTION;

INSERT INTO conditions
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
     ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, ErrorTextId, ScriptName, Comment)
SELECT 19, 0, guest.QuestID, 0, 0, 43, 0, 5, 1, 0, 0, 0, 'condition_draenor_inn_guest', 'Highlord Darion Mograine is the daily visitor'
FROM (SELECT 37163 AS QuestID UNION ALL SELECT 37238) guest
WHERE NOT EXISTS (
    SELECT 1 FROM conditions c
    WHERE c.SourceTypeOrReferenceId = 19 AND c.SourceGroup = 0 AND c.SourceEntry = guest.QuestID AND c.SourceId = 0
      AND c.ElseGroup = 0 AND c.ConditionTypeOrReference = 43 AND c.ConditionTarget = 0
      AND c.ConditionValue1 = 5 AND c.ConditionValue2 = 1 AND c.ConditionValue3 = 0
);

UPDATE quest_template_addon SET PrevQuestID = 37163 WHERE ID = 37238 AND PrevQuestID = 0;
UPDATE quest_template SET ItemDrop1 = 118625, ItemDropQuantity1 = 1 WHERE ID IN (37163, 37238) AND ItemDrop1 = 0;

UPDATE gameobject_template SET Data30 = Data1 WHERE entry = 237470 AND type = 3 AND Data1 = 56762 AND Data30 = 0;
UPDATE gameobject_loot_template SET Chance = 100
WHERE Entry = 56762 AND Item = 118625 AND QuestRequired = 1 AND LootMode = 6;

UPDATE gameobject SET spawnMask = 8388612
WHERE guid = 105377 AND id = 237470 AND map = 1176 AND spawnMask = 262;

COMMIT;
