-- Keep the native dialogue, pauses, and investigator SpellHit events.
START TRANSACTION;

SET @construct_old = EXISTS (SELECT 1 FROM creature_template WHERE entry=36599 AND AIName='SmartAI' AND ScriptName='')
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=36599 AND source_type=0)=11
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=36599 AND source_type=0 AND
        (id,link,event_type,event_param1,event_param2,action_type,action_param1,action_param2,target_type,target_param1,target_param2) IN
        ((4,5,55,2,36599,11,68998,0,11,36592,70),(5,0,61,0,0,11,68998,0,11,36593,70),
         (7,8,55,4,36599,11,68998,0,11,36592,70),(8,9,61,0,0,11,68998,0,11,36593,70),
         (9,0,61,0,0,15,14430,0,18,100,0),(10,0,58,4,36599,37,0,0,1,0,0)))=6
    AND NOT EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id=68998)
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=36599 AND SourceEntry=0);

SET @construct_new = EXISTS (SELECT 1 FROM creature_template WHERE entry=36599 AND AIName='SmartAI' AND ScriptName='npc_hacking_arcane_construct')
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=36599 AND source_type=0)=7
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=36599 AND source_type=0 AND
        (id,link,event_type,event_param1,event_param2,action_type,action_param1,action_param2,target_type,target_param1,target_param2) IN
        ((4,0,55,2,36599,45,1,2,1,0,0),(7,0,55,4,36599,45,1,4,1,0,0)))=2
    AND (SELECT COUNT(*) FROM spell_script_names WHERE spell_id=68998)=1
    AND EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id=68998 AND ScriptName='spell_hacking_construct_arcane_chaos')
    AND (SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=36599 AND SourceEntry=0)=1
    AND EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=36599 AND SourceEntry=0 AND
        SourceId=0 AND ElseGroup=0 AND ConditionTypeOrReference=9 AND ConditionTarget=0 AND ConditionValue1=14430 AND NegativeCondition=0 AND ScriptName='');

SET @construct_guard = IF((@construct_old OR @construct_new)
    AND EXISTS (SELECT 1 FROM creature WHERE guid=99403 AND id=36599 AND map=1 AND zoneId=16 AND areaId=1220)
    AND EXISTS (SELECT 1 FROM creature_template WHERE entry=36599 AND gossip_menu_id=36599 AND npcflag & 1)
    AND EXISTS (SELECT 1 FROM gossip_menu_option WHERE MenuId=36599 AND OptionID=0)
    AND (SELECT COUNT(*) FROM waypoints WHERE entry=36599)=4
    AND (SELECT COUNT(*) FROM waypoints WHERE entry=36599 AND pointid IN(1,2,3,4))=4
    AND EXISTS (SELECT 1 FROM quest_template_addon WHERE ID=14430 AND SpecialFlags & 2 AND PrevQuestID=14429)
    AND EXISTS (SELECT 1 FROM creature_questender WHERE id=36596 AND quest=14430)
    AND NOT EXISTS (SELECT 1 FROM quest_objectives WHERE QuestID=14430)
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE (SourceTypeOrReferenceId=22 AND SourceEntry IN(36599,-99403))
        OR (SourceTypeOrReferenceId=13 AND SourceEntry=68998))
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=36599 AND source_type=0 AND
        (id,link,event_type,event_param1,event_param2,action_type,action_param1,action_param2,target_type) IN
        ((0,1,62,36599,0,11,28371,0,1),(1,0,61,0,0,1,0,3000,1),(2,0,52,0,36599,53,1,36599,1),
         (3,0,40,2,36599,54,2000,0,1),(6,0,40,4,36599,54,2000,0,1)))=5
    AND (SELECT COUNT(*) FROM smart_scripts WHERE source_type=0 AND
        (entryorguid,id,event_type,event_param1,action_type,target_type) IN
        ((36592,14,8,68998,37,1),(36593,15,8,68998,37,1)))=2,
    'DO 0', 'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''Hacking the Construct source differs from verified data''');
PREPARE construct_guard FROM @construct_guard;
EXECUTE construct_guard;
DEALLOCATE PREPARE construct_guard;

UPDATE creature_template SET ScriptName='npc_hacking_arcane_construct' WHERE entry=36599 AND @construct_old;
UPDATE smart_scripts SET link=0,action_type=45,action_param1=1,action_param2=event_param1,
    target_type=1,target_param1=0,target_param2=0,comment='Arcane Construct - Pause at authored stop - Request Arcane Chaos'
WHERE entryorguid=36599 AND source_type=0 AND id IN(4,7) AND @construct_old;
DELETE FROM smart_scripts WHERE entryorguid=36599 AND source_type=0 AND id IN(5,8,9,10) AND @construct_old;
INSERT INTO spell_script_names (spell_id,ScriptName)
SELECT 68998,'spell_hacking_construct_arcane_chaos' WHERE @construct_old;
INSERT INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
SELECT 15,36599,0,0,0,9,0,14430,0,0,0,0,'','Arcane Construct option requires Hacking the Construct' WHERE @construct_old;
COMMIT;
