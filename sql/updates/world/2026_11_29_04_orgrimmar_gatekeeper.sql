-- Use the gatekeeper's authored combat actions with the existing guard behavior.
START TRANSACTION;

SET @gatekeeper_old = EXISTS (
    SELECT 1 FROM creature_template WHERE entry=35190 AND AIName='SmartAI' AND ScriptName='guard_generic'
);
SET @gatekeeper_new = EXISTS (
    SELECT 1 FROM creature_template WHERE entry=35190 AND AIName='SmartAI' AND ScriptName='npc_orgrimmar_gatekeeper'
);
SET @gatekeeper_guard = IF((@gatekeeper_old OR @gatekeeper_new)
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=35190 AND source_type=0)=IF(@gatekeeper_old,5,6)
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=35190 AND source_type=0 AND
        (id,link,event_type,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,
         action_type,action_param1,action_param2,target_type,target_param1,target_param2) IN
        ((0,0,4,30,1,0,0,0,0,1,0,0,1,0,0),(2,0,61,100,1,0,0,0,0,1,1,0,1,0,0),
         (3,0,9,100,0,0,5,11000,12000,11,40505,0,2,0,0),(4,0,25,100,0,0,0,0,0,49,0,0,11,35177,3)))=4
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=35190 AND source_type=0 AND
        id=1 AND event_type=2 AND event_chance=100 AND event_flags=1 AND event_param1=0 AND
        event_param2=30 AND event_param3=0 AND event_param4=0 AND action_param2=0 AND target_type=1 AND
        link=IF(@gatekeeper_old,2,5) AND action_type=IF(@gatekeeper_old,11,22) AND action_param1=IF(@gatekeeper_old,8599,1))
    AND (@gatekeeper_old OR EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=35190 AND source_type=0 AND
        id=5 AND link=2 AND event_type=61 AND event_chance=100 AND event_flags=1 AND action_type=11 AND
        action_param1=8599 AND action_param2=512 AND target_type=1))
    AND NOT EXISTS (SELECT 1 FROM smart_scripts s JOIN creature c ON s.entryorguid=-c.guid
        WHERE c.id=35190 AND s.source_type=0)
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry=35190),
    'DO 0', 'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''Orgrimmar Gatekeeper combat source differs from verified data''');
PREPARE gatekeeper_guard FROM @gatekeeper_guard;
EXECUTE gatekeeper_guard;
DEALLOCATE PREPARE gatekeeper_guard;

UPDATE creature_template SET ScriptName='npc_orgrimmar_gatekeeper' WHERE entry=35190 AND @gatekeeper_old;
-- Enter the Enrage phase once and retain its linked cast on temporary failure.
UPDATE smart_scripts SET link=5,action_type=22,action_param1=1,comment='Enter Enrage phase at 30% HP'
WHERE entryorguid=35190 AND source_type=0 AND id=1 AND @gatekeeper_old;
INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_chance,event_flags,action_type,action_param1,action_param2,target_type,comment)
SELECT 35190,0,5,2,61,100,1,11,8599,512,1,'Enrage at 30% HP - Retry rejected self cast' WHERE @gatekeeper_old;

-- The text is resolved by the Legion BroadcastText store.
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment)
SELECT 35190,line.group_id,line.id,'',line.chat_type,0,line.weight,0,0,0,line.broadcast_id,'Orgrimmar Gatekeeper combat dialogue'
FROM (
    SELECT 0 AS group_id,0 AS id,12 AS chat_type,50 AS weight,35437 AS broadcast_id
    UNION ALL SELECT 0,1,12,50,4921
    UNION ALL SELECT 0,2,12,50,2104
    UNION ALL SELECT 1,0,16,100,10677
) AS line
WHERE NOT EXISTS (SELECT 1 FROM creature_text existing WHERE existing.CreatureID=35190 AND existing.GroupID=line.group_id);
COMMIT;
