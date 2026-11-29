-- Record Stone Cold delivery only from the real Lugging a Goblin seat.
START TRANSACTION;

SET @stone_old = EXISTS (SELECT 1 FROM creature_template WHERE entry=35257 AND AIName='SmartAI' AND ScriptName='')
    AND (SELECT COUNT(*) FROM smart_scripts WHERE (entryorguid,source_type,id,link,event_type,event_param1,event_param2,action_type,action_param1,target_type) IN
        ((35257,0,0,0,73,0,0,80,3525700,1),(35257,0,6,7,38,0,1,15,14165,18),
         (35257,0,7,8,61,0,0,28,67032,18),(35257,0,8,0,61,0,0,41,0,1),
         (3525700,9,0,0,0,0,0,28,67023,1),(3525700,9,1,0,0,0,0,11,46598,7)))=6
    AND NOT EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id=67032);
SET @stone_new = EXISTS (SELECT 1 FROM creature_template WHERE entry=35257 AND AIName='SmartAI' AND ScriptName='npc_stone_cold_miner')
    AND EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id=67032 AND ScriptName='spell_stone_cold_lugging')
    AND NOT EXISTS (SELECT 1 FROM smart_scripts WHERE (entryorguid=35257 AND source_type=0 AND id IN(0,6,7,8)) OR
        (entryorguid=3525700 AND source_type=9));

SET @stone_guard = IF((@stone_old OR @stone_new)
    AND (SELECT COUNT(*) FROM creature WHERE id=35091 AND map=1 AND zoneId=16 AND guid IN(201881,250493))=2
    AND EXISTS (SELECT 1 FROM creature_template_addon WHERE entry=35257 AND auras='67023')
    AND EXISTS (SELECT 1 FROM npc_spellclick_spells WHERE npc_entry=35257 AND spell_id=67032 AND cast_flags=1 AND user_type=0)
    AND EXISTS (SELECT 1 FROM creature_queststarter WHERE id=35091 AND quest=14165)
    AND EXISTS (SELECT 1 FROM creature_questender WHERE id=35091 AND quest=14165)
    AND EXISTS (SELECT 1 FROM creature_questender WHERE id=35091 AND quest=14194)
    AND EXISTS (SELECT 1 FROM quest_objectives WHERE QuestID=14165 AND ID=267630 AND Type=10 AND StorageIndex=0 AND ObjectID=-1 AND Amount=0)
    AND EXISTS (SELECT 1 FROM quest_objectives WHERE QuestID=14194 AND ID=263693 AND Type=0 AND ObjectID=35375 AND Amount=8)
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=35091 AND source_type=0 AND id=0 AND event_type=60 AND
        action_type=45 AND action_param1=0 AND action_param2=1 AND target_type=11 AND target_param1=35257 AND target_param2=6)
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=35257 AND source_type=0 AND id=1 AND link=2 AND
        event_type=8 AND event_param1=67362 AND action_type=33 AND action_param1=35375 AND target_type=7)
    AND (SELECT COUNT(*) FROM smart_scripts WHERE action_type=80 AND action_param1=3525700)=IF(@stone_old,1,0)
    AND (SELECT COUNT(*) FROM smart_scripts WHERE source_type=9 AND entryorguid=3525700)=IF(@stone_old,2,0),
    'DO 0', 'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''Stone Cold source differs from verified data''');
PREPARE stone_guard FROM @stone_guard;
EXECUTE stone_guard;
DEALLOCATE PREPARE stone_guard;

UPDATE creature_template SET ScriptName='npc_stone_cold_miner' WHERE entry=35257 AND @stone_old;
INSERT INTO spell_script_names (spell_id,ScriptName) SELECT 67032,'spell_stone_cold_lugging' WHERE @stone_old;
DELETE FROM smart_scripts WHERE @stone_old AND ((entryorguid=35257 AND source_type=0 AND id IN(0,6,7,8)) OR
    (entryorguid=3525700 AND source_type=9));
COMMIT;
