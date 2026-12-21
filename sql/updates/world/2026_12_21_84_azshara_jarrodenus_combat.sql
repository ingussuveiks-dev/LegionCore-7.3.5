-- Restore the two existing combat timers to the original commander.
UPDATE creature_template
SET AIName='SmartAI'
WHERE entry=36884 AND AIName='' AND ScriptName='';

-- The two original half-lines belong to Hadouken, not to the start of combat.
UPDATE smart_scripts
SET link=0, comment='Commander Jarrodenus - On aggro - Speak'
WHERE entryorguid=36884 AND source_type=0 AND id=0 AND link=1 AND event_type=4 AND action_type=1 AND action_param1=0;

UPDATE smart_scripts
SET event_type=6, comment='Commander Jarrodenus - On death - Speak'
WHERE entryorguid=36884 AND source_type=0 AND id=1 AND link=0 AND event_type=61 AND action_type=1 AND action_param1=1;

INSERT IGNORE INTO creature_text
    (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment)
VALUES
    (36884,0,0,'',12,0,100,0,0,0,36716,'Commander Jarrodenus - Aggro'),
    (36884,1,0,'',12,0,100,0,0,0,36717,'Commander Jarrodenus - Death'),
    (36884,2,0,'',12,0,100,0,0,0,43407,'Commander Jarrodenus - Hadouken charge'),
    (36884,3,0,'',14,0,100,0,0,0,43408,'Commander Jarrodenus - Hadouken release');

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName)
VALUES (81005,'spell_azshara_jarrodenus_hadouken');
