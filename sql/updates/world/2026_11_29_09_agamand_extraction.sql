-- Preserve the Brill ritual and bind its two summons to the admitted quest attempt.
START TRANSACTION;

SET @agamand_shape =
    (SELECT COUNT(*) FROM creature_template WHERE entry IN(39117,38980,38981) AND AIName='SmartAI')=3
    AND (SELECT COUNT(*) FROM creature WHERE id IN(39117,38980,38981))=1
    AND EXISTS (SELECT 1 FROM creature WHERE guid=135448 AND id=39117 AND map=0 AND zoneId=85 AND areaId=159)
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=39117 AND source_type=0)=11
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=38980 AND source_type=0)=10
    AND NOT EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=-135448 AND source_type=0)
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=39117 AND source_type=0 AND id=0 AND link=1 AND
        event_type=62 AND event_param1=11156 AND event_param2=0 AND action_type=1)
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=39117 AND source_type=0 AND id=8 AND link=9 AND
        event_type=61 AND action_type=12 AND action_param1=38980 AND action_param5=0 AND target_type=8 AND
        ABS(target_x-2247.32)<0.01 AND ABS(target_y-226.72)<0.01 AND ABS(target_z-44.42)<0.01)
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=38980 AND source_type=0 AND id=8 AND link=9 AND
        event_type=52 AND event_param1=6 AND event_param2=38980 AND action_type=12 AND action_param1=38981 AND action_param5=0 AND target_type=1)
    AND (SELECT COUNT(*) FROM waypoints WHERE entry=39117 AND pointid BETWEEN 1 AND 4)=4
    AND EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=11156 AND SourceEntry=0
        AND ConditionTarget=0 AND ConditionTypeOrReference=9 AND ConditionValue1=25006 AND NegativeCondition=0)
    AND EXISTS (SELECT 1 FROM quest_objectives WHERE ID=263003 AND QuestID=25006 AND Type=0 AND StorageIndex=0 AND ObjectID=38981 AND Amount=1)
    AND EXISTS (SELECT 1 FROM creature_questender WHERE id=1499 AND quest=25006);

SET @agamand_old = (SELECT COUNT(*) FROM creature_template WHERE entry IN(39117,38980,38981) AND ScriptName='')=3
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid IN(39117,38980) AND source_type=0 AND id=8 AND
        action_param2=8 AND action_param3=0)=2
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=38981 AND source_type=0)=1
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=38981 AND source_type=0 AND id=0 AND link=0 AND
        event_type=25 AND action_type=49 AND target_type=18 AND target_param1=5);

SET @agamand_new = (SELECT COUNT(*) FROM creature_template WHERE (entry,ScriptName) IN
        ((39117,'npc_agamand_extraction_malia'),(38980,'npc_agamand_extraction_spirit'),(38981,'npc_agamand_extraction_shadow')))=3
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid IN(39117,38980) AND source_type=0 AND id=8 AND
        action_param2=3 AND action_param3=CASE entryorguid WHEN 39117 THEN 45000 ELSE 120000 END)=2
    AND NOT EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=38981 AND source_type=0);

SET @agamand_guard = IF(@agamand_shape AND (@agamand_old OR @agamand_new), 'DO 0',
    'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''Brill extraction differs from the verified ritual data''');
PREPARE agamand_guard FROM @agamand_guard;
EXECUTE agamand_guard;
DEALLOCATE PREPARE agamand_guard;

UPDATE creature_template SET ScriptName='npc_agamand_extraction_malia' WHERE entry=39117 AND @agamand_old;
UPDATE creature_template SET ScriptName='npc_agamand_extraction_spirit' WHERE entry=38980 AND @agamand_old;
UPDATE creature_template SET ScriptName='npc_agamand_extraction_shadow' WHERE entry=38981 AND @agamand_old;
UPDATE smart_scripts SET action_param2=3,action_param3=CASE entryorguid WHEN 39117 THEN 45000 ELSE 120000 END
    WHERE entryorguid IN(39117,38980) AND source_type=0 AND id=8 AND @agamand_old;
DELETE FROM smart_scripts WHERE entryorguid=38981 AND source_type=0 AND id=0 AND @agamand_old;

COMMIT;
