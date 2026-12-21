DELETE FROM smart_scripts
WHERE (entryorguid,source_type,id,link,event_type,event_param1,action_type,action_param1,target_type,target_param1,target_param2) IN
    ((35086,0,0,1,19,14146,28,65050,11,35177,300),
     (35086,0,1,0,61,0,28,65050,11,35190,200),
     (35086,0,2,3,20,14146,75,65050,11,35177,300),
     (35086,0,3,0,61,0,75,65050,11,35190,200));

INSERT IGNORE INTO spell_area
    (spell,area,quest_start,quest_end,aura_spell,racemask,classmask,active_event,gender,autocast,quest_start_status,quest_end_status)
VALUES
    (65051,4745,14146,0,0,0,0,0,2,1,10,0);

UPDATE creature_template_addon
SET auras = '65050 65051'
WHERE entry IN(35177,35190) AND auras = '65050';
