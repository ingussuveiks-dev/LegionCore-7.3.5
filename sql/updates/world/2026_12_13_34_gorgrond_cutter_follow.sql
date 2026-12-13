-- Keep Cutter's original summon greeting, then follow that personal summon owner.
INSERT INTO smart_scripts
(entryorguid,source_type,id,link,Difficulties,event_type,event_chance,event_flags,
 action_type,action_param1,action_param2,target_type,comment)
VALUES (82274,0,2,0,'',61,100,0,29,2,3,23,'Cutter - follow the summoner after the original greeting');

UPDATE smart_scripts SET link=2
WHERE entryorguid=82274 AND source_type=0 AND id=1 AND link=0
  AND event_type=54 AND action_type=1 AND action_param1=0;
