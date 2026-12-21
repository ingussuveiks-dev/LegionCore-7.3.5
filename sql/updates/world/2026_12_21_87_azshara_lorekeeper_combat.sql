-- Restore the existing Talrendis Lorekeeper combat script.
UPDATE creature_template SET AIName='SmartAI'
WHERE entry=36849 AND unit_class=2 AND AIName='' AND ScriptName='';

-- Either combat phase can enter retreat. Perform the flee from the same health event.
UPDATE smart_scripts SET link=11, event_phase_mask=3, comment='Talrendis Lorekeeper - At 15% health in either combat phase - Enter retreat'
WHERE entryorguid=36849 AND source_type=0 AND id=10 AND link=0 AND event_type=2 AND event_phase_mask=2
  AND event_param1=0 AND event_param2=15 AND action_type=22 AND action_param1=3;

-- Phase 3 uses bit 4. Flee supplies the standard emote used by the 7.3.5 data.
UPDATE smart_scripts SET event_type=61, event_phase_mask=4, event_flags=0, event_param2=0, action_param1=1,
    comment='Talrendis Lorekeeper - On entering retreat - Flee for assistance with emote'
WHERE entryorguid=36849 AND source_type=0 AND id=11 AND link=0 AND event_type=2 AND event_phase_mask=3
  AND event_param1=0 AND event_param2=15 AND action_type=25 AND action_param1=0;

-- Clear the one-shot aggro and retreat events as well as the phase for the next pull.
UPDATE smart_scripts SET event_phase_mask=0, event_flags=0, action_type=78, comment='Talrendis Lorekeeper - On evade - Reset combat events'
WHERE entryorguid=36849 AND source_type=0 AND id=12 AND link=0 AND event_type=7 AND event_phase_mask=3
  AND action_type=22 AND action_param1=0;

-- The old talk has no Lorekeeper line. Its replacement is the native flee emote above.
DELETE FROM smart_scripts
WHERE entryorguid=36849 AND source_type=0 AND id=13 AND link=0 AND event_type=2 AND event_phase_mask=3
  AND event_param1=0 AND event_param2=15 AND action_type=1 AND action_param1=0
  AND NOT EXISTS (SELECT 1 FROM creature_text WHERE CreatureID=36849 AND GroupID=0);
