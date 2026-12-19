-- All that Rises upgrades the genuine Torrent and uses its own four native abilities.
START TRANSACTION;

UPDATE creature_template
SET VehicleId=224, spell1=79222, spell2=79223, spell3=90677, spell4=79224,
    ScriptName='npc_vashjir_possessed_torrent'
WHERE entry=48620 AND VehicleId=0 AND ScriptName='';

-- TDB 735.00 Hallazeal and Ascended Zealot combat rows.
UPDATE creature_template SET AIName='SmartAI'
WHERE entry IN(41659,42361) AND AIName='' AND ScriptName='';

INSERT IGNORE INTO smart_scripts
    (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,
     event_param1,event_param2,event_param3,event_param4,action_type,
     action_param1,action_param2,target_type,comment)
VALUES
    (41659,0,0,0,0,0,100,0,6000,8000,14000,15000,11,90550,0,2,'Hallazeal - Arcane Barrage'),
    (41659,0,1,0,0,0,100,0,12000,12000,10000,22000,11,90551,0,2,'Hallazeal - Overwhelming Power'),
    (42361,0,0,0,0,0,100,0,0,0,3400,4700,11,57825,64,2,'Ascended Zealot - Frostbolt');

-- The first Torrent can still use its existing local source. The Vengeful
-- Torrent draws Essence from the original Ascended Zealots in the temple.
INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
     ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,
     ErrorTextId,ScriptName,Comment)
VALUES
    (13,3,79222,0,0,31,0,3,41659,0,0,0,'','Aquatic Blast - Hallazeal'),
    (13,3,79222,0,1,31,0,3,42361,0,0,0,'','Aquatic Blast - Ascended Zealot'),
    (13,1,79223,0,0,31,0,3,41659,0,0,0,'','Concussive Splash - Hallazeal'),
    (13,1,79223,0,1,31,0,3,42361,0,0,0,'','Concussive Splash - Ascended Zealot'),
    (13,3,79224,0,0,31,1,3,42325,0,0,0,'','Consume Essence - Possessed Torrent'),
    (13,3,79224,0,1,31,0,3,42361,0,0,0,'','Consume Essence - Ascended Zealot'),
    (13,3,79224,0,1,31,1,3,48620,0,0,0,'','Consume Essence - Vengeful Torrent');

COMMIT;
