-- Restore the four optional materials for Tanithria's native robe recipe.
START TRANSACTION;
SET @tanithria_ready :=
    EXISTS (SELECT 1 FROM quest_objectives WHERE ID=278885 AND QuestID=38945 AND Type=0
        AND StorageIndex=4 AND ObjectID=94349 AND Amount=1 AND Bugged=0)
    AND EXISTS (SELECT 1 FROM gameobject WHERE guid=110441 AND id=242640 AND map=1220 AND areaId=8415)
    AND (SELECT COUNT(*) FROM gameobject_loot_template WHERE QuestRequired=1 AND Chance=100 AND Reference=0 AND
        ((Entry=242633 AND Item=127286 AND MinCount=20 AND MaxCount=20) OR
         (Entry=242634 AND Item=127287 AND MinCount=1 AND MaxCount=1) OR
         (Entry=60878 AND Item=127289 AND MinCount=1 AND MaxCount=1) OR
         (Entry=60880 AND Item=127291 AND MinCount=1 AND MaxCount=1)))=4
    AND NOT EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=93542 AND source_type=0 AND id=0 AND NOT (
        link=0 AND event_type=19 AND event_param1=38945 AND action_type=33 AND action_param1=94349 AND target_type=7))
    AND NOT EXISTS (SELECT 1 FROM quest_objectives WHERE (ID IN(293793,293794,293795,293796)
        OR (QuestID=38945 AND StorageIndex BETWEEN 0 AND 3)) AND NOT (
        QuestID=38945 AND Type=1 AND Flags=4 AND Bugged=0 AND
        ((ID=293793 AND StorageIndex=0 AND ObjectID=127291 AND Amount=1) OR
         (ID=293794 AND StorageIndex=1 AND ObjectID=127289 AND Amount=1) OR
         (ID=293795 AND StorageIndex=2 AND ObjectID=127287 AND Amount=1) OR
         (ID=293796 AND StorageIndex=3 AND ObjectID=127286 AND Amount=20))))
    AND NOT EXISTS (SELECT 1 FROM spell_script_names WHERE (spell_id=186738 AND ScriptName<>'spell_tanithria_craft_robe')
        OR (spell_id=186017 AND ScriptName<>'spell_tanithria_reward_recipes'));
SET @tanithria_guard := IF(@tanithria_ready,'DO 0',
    'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''Tanithria: the original recipe, stock or managed objective slots differ''');
PREPARE tanithria_check FROM @tanithria_guard;
EXECUTE tanithria_check;
DEALLOCATE PREPARE tanithria_check;

DELETE FROM smart_scripts WHERE @tanithria_ready AND entryorguid=93542 AND source_type=0 AND id=0
    AND link=0 AND event_type=19 AND event_param1=38945 AND action_type=33 AND action_param1=94349 AND target_type=7;
INSERT INTO quest_objectives (ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,VerifiedBuild,Bugged)
SELECT material.ID,38945,1,material.Slot,material.Item,material.Amount,4,0,0,'',IF(material.ID=293793,0,25549),0
FROM (SELECT 293793 AS ID,0 AS Slot,127291 AS Item,1 AS Amount UNION ALL SELECT 293794,1,127289,1
    UNION ALL SELECT 293795,2,127287,1 UNION ALL SELECT 293796,3,127286,20) material
WHERE @tanithria_ready AND NOT EXISTS (SELECT 1 FROM quest_objectives WHERE ID=material.ID);
INSERT INTO spell_script_names (spell_id,ScriptName)
SELECT 186738,'spell_tanithria_craft_robe' WHERE @tanithria_ready AND NOT EXISTS
    (SELECT 1 FROM spell_script_names WHERE spell_id=186738 AND ScriptName='spell_tanithria_craft_robe');
INSERT INTO spell_script_names (spell_id,ScriptName)
SELECT 186017,'spell_tanithria_reward_recipes' WHERE @tanithria_ready AND NOT EXISTS
    (SELECT 1 FROM spell_script_names WHERE spell_id=186017 AND ScriptName='spell_tanithria_reward_recipes');
COMMIT;
