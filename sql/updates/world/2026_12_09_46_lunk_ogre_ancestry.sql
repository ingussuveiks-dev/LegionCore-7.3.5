START TRANSACTION;

INSERT INTO conditions
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
     ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, ErrorTextId, ScriptName, Comment)
SELECT 19, 0, 37142, 0, 0, 43, 0, 5, 1, 0, 0, 0, 'condition_draenor_inn_guest', 'Ogre Ancestry - Lunk is the daily visitor'
WHERE NOT EXISTS (
    SELECT 1 FROM conditions c
    WHERE c.SourceTypeOrReferenceId = 19 AND c.SourceGroup = 0 AND c.SourceEntry = 37142 AND c.SourceId = 0
      AND c.ElseGroup = 0 AND c.ConditionTypeOrReference = 43 AND c.ConditionTarget = 0
      AND c.ConditionValue1 = 5 AND c.ConditionValue2 = 1 AND c.ConditionValue3 = 0
);

UPDATE quest_template SET ItemDrop1 = 118646, ItemDropQuantity1 = 1 WHERE ID = 37142 AND ItemDrop1 = 0;

UPDATE gameobject_template SET Data30 = Data1 WHERE entry = 237477 AND type = 3 AND Data1 = 56769 AND Data30 = 0;
UPDATE gameobject_loot_template SET Chance = 100
WHERE Entry = 56769 AND Item = 118646 AND QuestRequired = 1 AND LootMode = 3;
-- Match the historical shared object phase and keep its location.
UPDATE gameobject SET spawnMask = 6, phaseMask = 1, PhaseId = ''
WHERE guid = 105411 AND id = 237477 AND map = 1175 AND spawnMask IN (6, 262) AND phaseMask = 65535 AND PhaseId = '3613';

COMMIT;
