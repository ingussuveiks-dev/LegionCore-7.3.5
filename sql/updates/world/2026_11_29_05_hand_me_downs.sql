-- Use the native cover spell and acknowledge the pack before the source despawns.
START TRANSACTION;

SET @supplies_old = (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=36756 AND source_type=0)=2
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=36756 AND source_type=0 AND
        (id,link,event_type,event_chance,event_flags,event_param1,event_param2,action_type,action_param1,action_param2,target_type) IN
        ((0,1,73,100,1,0,0,85,69261,16,7),(1,0,61,100,0,0,0,41,0,0,1)))=2
    AND NOT EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id IN(69261,69262))
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=36756 AND SourceEntry=69262);

SET @supplies_new = NOT EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=36756 AND source_type=0)
    AND (SELECT COUNT(*) FROM spell_script_names WHERE spell_id IN(69261,69262))=1
    AND EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id=69262 AND ScriptName='spell_hand_me_downs_supplies')
    AND (SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=36756 AND SourceEntry=69262)=1
    AND EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=36756 AND SourceEntry=69262
        AND SourceId=0 AND ElseGroup=0 AND ConditionTypeOrReference=9 AND ConditionTarget=0 AND ConditionValue1=14469
        AND NegativeCondition=0 AND ScriptName='');

SET @supplies_guard = IF((@supplies_old OR @supplies_new)
    AND EXISTS (SELECT 1 FROM creature_template WHERE entry=36756 AND AIName='SmartAI' AND ScriptName='' AND (npcflag & 16777216)=16777216)
    AND EXISTS (SELECT 1 FROM creature WHERE id=36756 AND map=1 AND zoneId=16 AND areaId IN(1221,1233))
    AND (SELECT COUNT(*) FROM npc_spellclick_spells WHERE npc_entry=36756)=1
    AND EXISTS (SELECT 1 FROM npc_spellclick_spells WHERE npc_entry=36756 AND spell_id=69262 AND cast_flags=1 AND user_type=0)
    AND NOT EXISTS (SELECT 1 FROM smart_scripts s JOIN creature c ON s.entryorguid=-c.guid WHERE c.id=36756 AND s.source_type=0)
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE (SourceTypeOrReferenceId=22 AND SourceEntry=36756)
        OR (SourceTypeOrReferenceId IN(13,17) AND SourceEntry IN(69261,69262)))
    AND EXISTS (SELECT 1 FROM quest_objectives WHERE ID=266757 AND QuestID=14469 AND Type=1 AND StorageIndex=0 AND ObjectID=49599 AND Amount=12)
    AND EXISTS (SELECT 1 FROM creature_queststarter WHERE id=36749 AND quest=14469)
    AND EXISTS (SELECT 1 FROM creature_questender WHERE id=36749 AND quest=14469),
    'DO 0', 'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''Hand-me-downs source differs from verified data''');
PREPARE supplies_guard FROM @supplies_guard;
EXECUTE supplies_guard;
DEALLOCATE PREPARE supplies_guard;

DELETE FROM smart_scripts WHERE entryorguid=36756 AND source_type=0 AND id IN(0,1) AND @supplies_old;
INSERT INTO spell_script_names (spell_id,ScriptName)
SELECT 69262,'spell_hand_me_downs_supplies' WHERE @supplies_old;
INSERT INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
SELECT 18,36756,69262,0,0,9,0,14469,0,0,0,0,'','Dead Soldier spellclick requires Hand-me-downs' WHERE @supplies_old;
COMMIT;
