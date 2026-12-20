-- Keep both native summon casts and the original cannon presentation list.
UPDATE creature_template
SET ScriptName='npc_tanaan_fel_defense_cannon'
WHERE entry=91884 AND AIName='SmartAI' AND ScriptName='';

UPDATE smart_scripts
SET event_type=72, event_param1=1, event_param2=0, comment='Fel Defense Cannon - Confirmed destruction - Play the original presentation'
WHERE entryorguid=91884 AND source_type=0 AND id=0 AND event_type=10 AND action_type=80 AND action_param1=9188400;

UPDATE gameobject_template
SET ScriptName='go_tanaan_fel_defense_ammunition'
WHERE entry=240914 AND type=22 AND Data0=182283 AND ScriptName='';

-- The shared scout templates retain their native timed lists after the cannon sequence.
DELETE FROM conditions
WHERE SourceTypeOrReferenceId=22 AND SourceGroup=1 AND SourceEntry IN(90238,91923) AND SourceId=0
  AND Comment LIKE 'Fel Defense Cannon - scout:%';

INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, ErrorTextId, ScriptName, Comment)
VALUES
 (22,1,90238,0,0,22,0,1464,0,0,0,0,'','Fel Defense Cannon - scout: Tanaan Jungle'),
 (22,1,90238,0,0,9,0,37934,0,0,0,0,'','Fel Defense Cannon - scout: accepted Horde quest'),
 (22,1,90238,0,0,41,0,37934,90260,1,0,0,'','Fel Defense Cannon - scout: reached the cannon'),
 (22,1,90238,0,0,41,0,37934,90238,1,1,0,'','Fel Defense Cannon - scout: first meeting'),
 (22,1,91923,0,0,22,0,1464,0,0,0,0,'','Fel Defense Cannon - scout: Tanaan Jungle'),
 (22,1,91923,0,0,9,0,38444,0,0,0,0,'','Fel Defense Cannon - scout: accepted Alliance quest'),
 (22,1,91923,0,0,41,0,38444,90260,1,0,0,'','Fel Defense Cannon - scout: reached the cannon'),
 (22,1,91923,0,0,41,0,38444,91872,1,0,0,'','Fel Defense Cannon - scout: destroyed the cannon'),
 (22,1,91923,0,0,41,0,38444,91923,1,1,0,'','Fel Defense Cannon - scout: first meeting');
