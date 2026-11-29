-- Despawn only after the native reward spell stores the seed for the net user.
START TRANSACTION;

SET @bloodpetal_old = (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=38202 AND source_type=0)=2
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=38202 AND source_type=0 AND
        (id,link,event_type,event_chance,event_flags,event_param1,event_param2,action_type,action_param1,action_param2,target_type) IN
        ((0,1,8,100,1,71349,0,11,71353,0,7),(1,0,61,100,1,0,0,41,0,0,1)))=2
    AND NOT EXISTS (SELECT 1 FROM spell_script_names WHERE ABS(spell_id) IN(71349,71353));

SET @bloodpetal_new = NOT EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=38202 AND source_type=0)
    AND (SELECT COUNT(*) FROM spell_script_names WHERE ABS(spell_id) IN(71349,71353))=1
    AND EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id=71349 AND ScriptName='spell_garls_net');

SET @bloodpetal_guard = IF((@bloodpetal_old OR @bloodpetal_new)
    AND EXISTS (SELECT 1 FROM creature_template WHERE entry=38202 AND AIName='SmartAI' AND ScriptName='')
    AND EXISTS (SELECT 1 FROM creature WHERE id=38202 AND map=1 AND zoneId=490 AND areaId IN(490,1942))
    AND NOT EXISTS (SELECT 1 FROM creature WHERE id=38202 AND (map<>1 OR zoneId<>490 OR areaId NOT IN(490,1942)))
    AND NOT EXISTS (SELECT 1 FROM smart_scripts s JOIN creature c ON s.entryorguid=-CAST(c.guid AS SIGNED)
        WHERE s.source_type=0 AND c.id=38202)
    AND (SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry=71349)=1
    AND EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=13 AND SourceGroup=3 AND SourceEntry=71349 AND
        SourceId=0 AND ElseGroup=0 AND ConditionTypeOrReference=31 AND ConditionTarget=0 AND ConditionValue1=3 AND
        ConditionValue2=38202 AND ConditionValue3=0 AND NegativeCondition=0 AND ScriptName='')
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE (SourceTypeOrReferenceId=22 AND SourceEntry=38202) OR
        (SourceTypeOrReferenceId=17 AND SourceEntry IN(71349,71353)))
    AND EXISTS (SELECT 1 FROM quest_template WHERE ID=24686 AND StartItem=50441)
    AND EXISTS (SELECT 1 FROM quest_objectives WHERE ID=267217 AND QuestID=24686 AND Type=1 AND StorageIndex=0 AND ObjectID=50253 AND Amount=4)
    AND EXISTS (SELECT 1 FROM creature_questender WHERE id=38274 AND quest=24686),
    'DO 0', 'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''Bloodpetal seed source differs from the verified quest and net data''');
PREPARE bloodpetal_guard FROM @bloodpetal_guard;
EXECUTE bloodpetal_guard;
DEALLOCATE PREPARE bloodpetal_guard;

DELETE FROM smart_scripts WHERE entryorguid=38202 AND source_type=0 AND id IN(0,1) AND @bloodpetal_old;
INSERT INTO spell_script_names (spell_id,ScriptName)
SELECT 71349,'spell_garls_net' WHERE @bloodpetal_old;
COMMIT;
