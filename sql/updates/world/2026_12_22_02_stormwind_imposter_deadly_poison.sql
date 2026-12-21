START TRANSACTION;

-- The 26972 creature spell list records Deadly Poison on the disguised Shaw.
-- Use the native cast, short range and two-minute recovery. Phase 1 ends at the reveal.
INSERT IGNORE INTO smart_scripts
    (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,
     event_param1,event_param2,event_param3,event_param4,action_type,action_param1,target_type,comment)
VALUES
    (111307,0,12,0,0,1,100,0,6500,8500,120000,120000,11,3583,2,'The Imposter - Disguised Shaw Deadly Poison');

COMMIT;
