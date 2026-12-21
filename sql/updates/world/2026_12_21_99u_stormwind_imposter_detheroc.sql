START TRANSACTION;

-- The native periodic aura 221758 casts the teleport effect in 221760.
INSERT IGNORE INTO spell_target_position
    (id,target_map,target_position_x,target_position_y,target_position_z,target_orientation)
VALUES (221760,0,-8702.96,314.622,101.095,5.54376);

-- The WDB record already supplies Detheroc's original display and health modifier.
-- Match the authored disguise's combat stats across the identity change.
INSERT IGNORE INTO creature_template
    (entry,minlevel,maxlevel,HealthScalingExpansion,faction,speed_walk,speed_run,speed_fly,scale,dmg_multiplier,
     baseattacktime,rangeattacktime,unit_class,unit_flags,unit_flags2,RegenHealth,ControllerID)
VALUES (111192,110,110,6,2074,1,1.14286,1.14286,1,1,2000,2000,8,32768,2048,1,-1);

UPDATE creature_template SET ScriptName='npc_stormwind_imposter_detheroc'
WHERE entry=111307 AND AIName='SmartAI' AND ScriptName='';

-- This actor's reveal and actual-death credit move to the quest-scoped SmartAI delegate.
DELETE FROM smart_scripts
WHERE entryorguid=111307 AND source_type=0 AND
    ((id=1 AND link=2 AND event_type=2 AND action_type=1 AND action_param1=0) OR
     (id=2 AND event_type=61 AND action_type=3 AND action_param1=111192) OR
     (id=4 AND event_type=6 AND action_type=33 AND action_param1=114369));
UPDATE smart_scripts SET event_phase_mask=1
WHERE entryorguid=111307 AND source_type=0 AND id=0 AND event_type=0 AND action_type=11 AND action_param1=96098;
UPDATE smart_scripts SET event_phase_mask=2
WHERE entryorguid=111307 AND source_type=0 AND event_type=2 AND
    ((id=3 AND action_type=206 AND action_param1=3183) OR (id IN (5,6) AND action_type=1));
INSERT IGNORE INTO smart_scripts
    (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,
     event_param1,event_param2,event_param3,event_param4,action_type,action_param1,target_type,comment)
VALUES
    (111307,0,7,0,38,0,100,0,37689,1,0,0,22,1,1,'The Imposter - Disguised combat phase'),
    (111307,0,8,0,38,0,100,0,37689,2,0,0,22,2,1,'The Imposter - Revealed combat phase');

CREATE TEMPORARY TABLE imposter_detheroc_text AS SELECT * FROM creature_text WHERE CreatureID=111307 AND GroupID IN (1,2);
INSERT IGNORE INTO creature_text
    (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,MinTimer,MaxTimer,SpellID,comment)
SELECT 111192,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,MinTimer,MaxTimer,SpellID,comment
FROM imposter_detheroc_text;
DROP TEMPORARY TABLE imposter_detheroc_text;

UPDATE conversation_creature SET creatureId=111192
WHERE entry=3183 AND id=0 AND creatureId=111307;

COMMIT;
