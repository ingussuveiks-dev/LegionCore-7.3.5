START TRANSACTION;

-- These original targets were overwritten by independent combat events.
-- Reconnect the Rifleman's gossip, respawn and aggro actions to real LINK rows.
INSERT IGNORE INTO smart_scripts
    (entryorguid, source_type, id, link, event_type, event_chance,
     action_type, action_param1, target_type, comment)
VALUES (27225,0,24,0,61,100,72,0,7,'Forgotten Rifleman - Close gossip after the credit option'),
       (27225,0,25,0,61,100,20,0,1,'Forgotten Rifleman - Stop autoattack on respawn'),
       (27225,0,26,0,61,100,22,1,1,'Forgotten Rifleman - Enter combat phase after the opening shot');

UPDATE smart_scripts SET link = 24
WHERE entryorguid = 27225 AND source_type = 0 AND id = 0 AND link = 1
  AND event_type = 62 AND event_param1 = 9543 AND event_param2 = 0 AND action_type = 85 AND action_param1 = 48830;
UPDATE smart_scripts SET link = 25
WHERE entryorguid = 27225 AND source_type = 0 AND id = 2 AND link = 3
  AND event_type = 11 AND action_type = 21 AND action_param1 = 0;
UPDATE smart_scripts SET link = 26
WHERE entryorguid = 27225 AND source_type = 0 AND id = 5 AND link = 6
  AND event_type = 4 AND action_type = 11 AND action_param1 = 15547;

-- The periodic Shot and Concussive Shot have their own combat timers.
UPDATE smart_scripts SET id = 27, link = 0
WHERE entryorguid = 27225 AND source_type = 0 AND id = 7 AND link = 8
  AND event_type = 0 AND action_type = 11 AND action_param1 = 15547;

-- Finding the gastritis target moves the Proto-Drake into phase one.
-- The phase update is the end of the chain, as in the 7.3.5 reference.
UPDATE smart_scripts SET link = 0
WHERE entryorguid = 23689 AND source_type = 0 AND id = 5 AND link = 3
  AND event_type = 61 AND action_type = 22 AND action_param1 = 1;

COMMIT;
