-- Keep Gorgal through the defense and remove Kurak's spawn-time departure signal.
START TRANSACTION;

SET @centaur_old = EXISTS (SELECT 1 FROM creature_template WHERE entry=34634 AND AIName='SmartAI' AND ScriptName='')
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=34634 AND source_type=0 AND id=5 AND link=0
        AND event_type=38 AND event_param1=1 AND event_param2=1 AND action_type=41 AND action_param1=0 AND target_type=1)
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=34635 AND source_type=0 AND id=2 AND link=3
        AND event_type=54 AND action_type=49 AND target_type=7)
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=34635 AND source_type=0 AND id=3 AND link=0
        AND event_type=61 AND action_type=45 AND action_param1=1 AND action_param2=1 AND target_type=7);

SET @centaur_new = EXISTS (SELECT 1 FROM creature_template WHERE entry=34634 AND AIName='SmartAI' AND ScriptName='npc_gorgal_centaur_defense')
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=34635 AND source_type=0 AND id=2 AND link=0
        AND event_type=54 AND action_type=49 AND target_type=7)
    AND NOT EXISTS (SELECT 1 FROM smart_scripts WHERE source_type=0 AND ((entryorguid=34634 AND id=5) OR (entryorguid=34635 AND id=3)));

SET @centaur_guard = IF((@centaur_old OR @centaur_new)
    AND EXISTS (SELECT 1 FROM creature_template WHERE entry=34635 AND AIName='SmartAI' AND ScriptName='')
    AND EXISTS (SELECT 1 FROM creature WHERE guid=87547 AND id=34634 AND map=1 AND zoneId=17)
    AND EXISTS (SELECT 1 FROM creature_queststarter WHERE id=34634 AND quest=13995)
    AND EXISTS (SELECT 1 FROM creature_questender WHERE id=34638 AND quest=13995)
    AND EXISTS (SELECT 1 FROM quest_objectives WHERE ID=266467 AND QuestID=13995 AND Type=0 AND ObjectID=34635 AND Amount=1)
    AND (SELECT COUNT(*) FROM waypoints WHERE entry=34634 AND pointid BETWEEN 1 AND 5)=5
    AND (SELECT COUNT(*) FROM smart_scripts WHERE (entryorguid,source_type,id,link,event_type,event_param1,action_type,action_param1,target_type) IN
        ((34634,0,0,1,19,13995,81,0,1),(34634,0,1,0,61,0,80,3463400,1),
         (34634,0,2,3,58,5,11,65804,1),(34634,0,3,4,61,0,80,3463401,1),(34634,0,4,0,61,0,101,0,1),
         (3463400,9,1,0,0,1000,53,1,1),(3463401,9,6,0,0,25000,12,34635,8)))=7
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=34634 AND source_type=0 AND id=2
        AND ((@centaur_old AND event_param2=0) OR (@centaur_new AND event_param2=34634)))
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=22
        AND SourceEntry IN(34634,-87547,34635,3463400,3463401)),
    'DO 0', 'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''King of Centaur Mountain source differs from verified data''');
PREPARE centaur_guard FROM @centaur_guard;
EXECUTE centaur_guard;
DEALLOCATE PREPARE centaur_guard;

UPDATE creature_template SET ScriptName='npc_gorgal_centaur_defense' WHERE entry=34634 AND @centaur_old;
UPDATE smart_scripts SET event_param2=34634 WHERE entryorguid=34634 AND source_type=0 AND id=2 AND @centaur_old;
UPDATE smart_scripts SET link=0 WHERE entryorguid=34635 AND source_type=0 AND id=2 AND @centaur_old;
DELETE FROM smart_scripts WHERE source_type=0 AND ((entryorguid=34634 AND id=5) OR (entryorguid=34635 AND id=3)) AND @centaur_old;
COMMIT;
