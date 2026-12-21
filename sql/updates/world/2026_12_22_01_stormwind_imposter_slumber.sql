START TRANSACTION;

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName)
VALUES (217003,'spell_stormwind_imposter_slumber');

-- Preserve the actual phase, cast and broadcast from the Detheroc fight.
INSERT IGNORE INTO smart_scripts
    (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,
     event_param1,event_param2,event_param3,event_param4,action_type,action_param1,target_type,comment)
VALUES
    (111307,0,11,6,0,2,100,0,19500,20500,20000,22000,11,217003,2,'The Imposter - Detheroc Slumber Fog');

UPDATE smart_scripts SET event_type=61,event_flags=0,event_param1=0,event_param2=0,target_type=1
WHERE entryorguid=111307 AND source_type=0 AND id=6 AND link=0 AND event_type=2 AND event_phase_mask=2
  AND event_flags=1 AND event_param1=0 AND event_param2=30 AND action_type=1 AND action_param1=2;

-- Leaving one physical cloud removes only that cloud's sleep.
UPDATE areatrigger_actions SET actionType=13
WHERE entry=7520 AND customEntry=0 AND id=1 AND moment=42 AND actionType=1 AND targetFlags=4096 AND spellId=217017;

COMMIT;
