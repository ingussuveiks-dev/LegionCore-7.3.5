START TRANSACTION;

-- Scene package 705 gives the forge and post-scene camp positions.
INSERT IGNORE INTO creature
    (guid,id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,spawntimesecs)
VALUES (25310210,74977,1116,6720,6805,1,1,6663.819336,3528.833252,119.978325,4.188790,180),
       (25310211,76452,1116,6720,6805,1,1,6654.347168,3551.262207,122.789429,2.482120,180);

UPDATE creature_template
SET ScriptName = 'npc_frostfire_nashra'
WHERE entry IN (74977,76452) AND AIName = '' AND ScriptName = '';

UPDATE gameobject_template
SET Data8 = 33838, Data10 = 1, ScriptName = 'go_frostfire_fomic_ore'
WHERE entry = 226872 AND type = 3 AND Data0 = 2175 AND Data1 = 51463 AND ScriptName = '';

INSERT IGNORE INTO gameobject_loot_template
    (Entry,Item,Reference,Chance,QuestRequired,LootMode,GroupId,MinCount,MaxCount,Comment)
VALUES (51463,108492,0,100,1,1,0,1,1,'Fomic Ore Deposit - Fomic Ore');

INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,Comment)
VALUES (4,51463,108492,0,0,9,0,33838,0,0,0,'Fomic Ore - active Smeltcraft'),
       (4,51463,108492,0,0,2,0,108736,1,0,0,'Fomic Ore - carried mining pick');

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName)
VALUES (155079,'spell_frostfire_fomic_ore');

UPDATE quest_template SET ItemDrop2 = 108492, ItemDropQuantity2 = 20
WHERE ID = 33838 AND ItemDrop2 = 0 AND ItemDropQuantity2 = 0;

UPDATE spell_scene SET ScriptName = 'scene_frostfire_smeltcraft'
WHERE SceneScriptPackageID = 705 AND MiscValue = 444 AND (ScriptName IS NULL OR ScriptName = '');

INSERT IGNORE INTO creature_queststarter (id,quest) VALUES (76452,34729);
UPDATE quest_template_addon SET PrevQuestID = 33838 WHERE ID = 34729 AND PrevQuestID = 0;

COMMIT;
