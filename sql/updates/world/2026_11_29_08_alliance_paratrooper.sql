-- Use native ranged combat movement for the actual threat target.
START TRANSACTION;

SET @paratrooper_rows = (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=39069 AND source_type=0)=4
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=39069 AND source_type=0 AND
        (id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,
         action_type,action_param1,target_type) IN
        ((0,0,9,0,100,0,0,30,4500,5700,11,6660,2),(1,2,9,0,100,0,30,50,0,0,19,32772,1),
         (3,0,9,0,100,0,20,30,0,0,18,32772,1)))=3;

SET @paratrooper_old = EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=39069 AND source_type=0 AND id=2
    AND link=0 AND event_type=61 AND event_phase_mask=0 AND event_chance=100 AND event_flags=0
    AND action_type=29 AND action_param1=20 AND action_param2=0 AND action_param3=0 AND action_param4=0 AND action_param5=0 AND action_param6=0
    AND target_type=17 AND target_param1=30 AND target_param2=50);

SET @paratrooper_new = EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=39069 AND source_type=0 AND id=2
    AND link=0 AND event_type=61 AND event_phase_mask=0 AND event_chance=100 AND event_flags=0
    AND action_type=79 AND action_param1=20 AND action_param2=0 AND action_param3=0 AND action_param4=0 AND action_param5=0 AND action_param6=0
    AND target_type=1 AND target_param1=0 AND target_param2=0);

SET @paratrooper_guard = IF(@paratrooper_rows AND (@paratrooper_old OR @paratrooper_new)
    AND EXISTS (SELECT 1 FROM creature_template WHERE entry=39069 AND AIName='SmartAI' AND ScriptName='' AND unit_flags=32772 AND faction=16)
    AND EXISTS (SELECT 1 FROM creature WHERE id=39069 AND map=648 AND zoneId=4720 AND areaId=4914)
    AND NOT EXISTS (SELECT 1 FROM creature WHERE id=39069 AND (map<>648 OR zoneId<>4720 OR areaId<>4914))
    AND NOT EXISTS (SELECT 1 FROM smart_scripts s JOIN creature c ON s.entryorguid=-CAST(c.guid AS SIGNED)
        WHERE s.source_type=0 AND c.id=39069),
    'DO 0', 'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''Alliance Paratrooper source differs from the verified combat path''');
PREPARE paratrooper_guard FROM @paratrooper_guard;
EXECUTE paratrooper_guard;
DEALLOCATE PREPARE paratrooper_guard;

UPDATE smart_scripts
SET action_type=79,target_type=1,target_param1=0,target_param2=0,
    comment='Alliance Paratrooper - Linked - Chase the current victim at ranged distance'
WHERE entryorguid=39069 AND source_type=0 AND id=2 AND @paratrooper_old;

COMMIT;
