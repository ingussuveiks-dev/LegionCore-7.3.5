-- Keep the phase 5354 Neptulon above the water and within reach of the ritual ledge.
UPDATE creature SET position_z=-26
WHERE guid=11377886 AND id=106291 AND map=1469 AND PhaseId='5354'
    AND ABS(position_z-(-40.7308))<0.001;

INSERT INTO creature_movement_override (SpawnId,Ground,Swim,Flight)
SELECT guid,0,0,1 FROM creature
WHERE guid=11377886 AND id=106291 AND map=1469 AND PhaseId='5354' AND position_z=-26
    AND NOT EXISTS (SELECT 1 FROM creature_movement_override WHERE SpawnId=11377886);

-- After the water aura and tremor, play the invocation and Neptulon's reply.
-- The original reward event called this same conversation after the turn-in.
INSERT INTO smart_scripts
    (entryorguid,source_type,id,link,event_type,event_chance,action_type,action_param1,target_type,comment)
SELECT phase_totem.entryorguid,0,3,0,61,100,206,neptulon.action_param1,7,
    'Summoning Totem - On ritual link - Start the Ritual of Tides conversation'
FROM smart_scripts AS phase_totem
JOIN smart_scripts AS neptulon ON neptulon.entryorguid=106291 AND neptulon.source_type=0
    AND neptulon.id=1 AND neptulon.event_type=20 AND neptulon.event_param1=42114
    AND neptulon.action_type=206 AND neptulon.action_param1=2048
LEFT JOIN smart_scripts AS existing ON existing.entryorguid=106346 AND existing.source_type=0 AND existing.id=3
WHERE phase_totem.entryorguid=106346 AND phase_totem.source_type=0 AND phase_totem.id=2
    AND phase_totem.link=3 AND phase_totem.event_type=61
    AND phase_totem.action_type=85 AND phase_totem.action_param1=210823 AND existing.id IS NULL;

DELETE old_reward
FROM smart_scripts AS old_reward
JOIN smart_scripts AS ritual ON ritual.entryorguid=106346 AND ritual.source_type=0 AND ritual.id=3
    AND ritual.event_type=61 AND ritual.action_type=206 AND ritual.action_param1=2048 AND ritual.target_type=7
WHERE old_reward.entryorguid=106291 AND old_reward.source_type=0 AND old_reward.id=1
    AND old_reward.event_type=20 AND old_reward.event_param1=42114
    AND old_reward.action_type=206 AND old_reward.action_param1=2048 AND old_reward.target_type=7;

-- This core sums the actor durations and adds 5 seconds. The imported
-- 21-second lifetime expired before the final line at 118.509 seconds.
UPDATE conversation_creature SET duration=115000
WHERE entry=2048 AND id=2 AND creatureId=106291 AND duration=4000;
