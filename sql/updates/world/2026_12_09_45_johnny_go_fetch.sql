START TRANSACTION;

INSERT INTO conditions
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
     ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, ErrorTextId, ScriptName, Comment)
SELECT 19, 0, 37146, 0, 0, 43, 0, 5, 1, 0, 0, 0, 'condition_draenor_inn_guest', 'Go Fetch - Johnny Awesome is the daily visitor'
WHERE NOT EXISTS (
    SELECT 1 FROM conditions c
    WHERE c.SourceTypeOrReferenceId = 19 AND c.SourceGroup = 0 AND c.SourceEntry = 37146 AND c.SourceId = 0
      AND c.ElseGroup = 0 AND c.ConditionTypeOrReference = 43 AND c.ConditionTarget = 0
      AND c.ConditionValue1 = 5 AND c.ConditionValue2 = 1 AND c.ConditionValue3 = 0
);

UPDATE quest_template SET ItemDrop1 = 118648, ItemDropQuantity1 = 1 WHERE ID = 37146 AND ItemDrop1 = 0;

-- Match the historical position and the original Normal-mode loot mask.
INSERT INTO gameobject
    (guid, id, map, zoneId, areaId, spawnMask, phaseMask, position_x, position_y, position_z,
     orientation, rotation2, rotation3, spawntimesecs, animprogress, state)
SELECT 25800023, 237479, 1182, 6912, 6912, 2, 1, 1734.24, 2793.38, 40.643,
       6.21213, -0.0355177, 0.999369, 120, 255, 1
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE guid = 25800023 OR (id = 237479 AND map = 1182));

UPDATE gameobject_template SET Data30 = Data1 WHERE entry = 237479 AND type = 3 AND Data1 = 56771 AND Data30 = 0;
UPDATE gameobject_loot_template SET Chance = 100
WHERE Entry = 56771 AND Item = 118648 AND QuestRequired = 1 AND LootMode = 1;

COMMIT;
