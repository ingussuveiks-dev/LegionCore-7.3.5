START TRANSACTION;

-- The 26972 creature_template_spell records for 111307 identify these casts.
-- Phase 2 starts only after the scoped actor reaches the lower barracks as Detheroc.
INSERT IGNORE INTO smart_scripts
    (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,
     event_param1,event_param2,event_param3,event_param4,action_type,action_param1,target_type,comment)
VALUES
    (111307,0,9,5,0,2,100,0,5000,6000,22000,22500,11,219616,2,'The Imposter - Detheroc Carrion Swarm'),
    (111307,0,10,0,0,2,100,0,12500,13500,4500,5000,11,225427,2,'The Imposter - Detheroc Mind Blast');

-- BroadcastText 121790 accompanies the start of Carrion Swarm, including repeats.
UPDATE smart_scripts SET event_type=61,event_flags=0,event_param1=0,event_param2=0,target_type=1
WHERE entryorguid=111307 AND source_type=0 AND id=5 AND link=0 AND event_type=2 AND event_phase_mask=2
  AND event_flags=1 AND event_param1=0 AND event_param2=60 AND action_type=1 AND action_param1=1;

COMMIT;
