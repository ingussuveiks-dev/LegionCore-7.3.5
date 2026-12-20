-- A defeated Construct ejects Socrethar. Only the real Soul can finish this encounter.
UPDATE instance_encounters SET creditType=2,comment='Socrethar the Eternal'
WHERE entry=1794 AND creditEntry=90296 AND creditType=0;
DELETE FROM creature_ai_instance WHERE instanceId=1448 AND entry=90296 AND bossid=7;

UPDATE creature_template
SET AIName='',ScriptName='npc_hfc_socrethar_construct',flags_extra=flags_extra & ~1,
    spell1=182635,spell2=182992,spell3=182994,spell4=182997,spell5=190651,spell8=0
WHERE entry=90296 AND VehicleId=4070 AND AIName='SmartAI' AND ScriptName='';
UPDATE creature_template SET ScriptName='npc_hfc_socrethar_soul'
WHERE entry=92330 AND AIName='' AND ScriptName='';
UPDATE creature_template
SET ScriptName='npc_hfc_socrethar_reinforcement',minlevel=102,maxlevel=102,faction=1771
WHERE entry IN(91938,91941,92767,95101) AND minlevel=1 AND maxlevel=1 AND faction=35 AND AIName='' AND ScriptName='';

-- Instance room doors track the whole encounter. The original death row opened a chest during ejection.
DELETE FROM smart_scripts
WHERE source_type=0 AND entryorguid=90296 AND
    ((id BETWEEN 5 AND 10 AND action_type=9 AND target_param1 IN(242360,242361)) OR
     (id=12 AND event_type=6 AND action_type=50 AND action_param1=243568));

-- Use the authored ejection, barrier and vehicle control spells with the active encounter actors.
INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES
(183023,'spell_hfc_socrethar_owned_soul'),
(184053,'spell_hfc_socrethar_owned_soul'),
(190466,'spell_hfc_socrethar_incomplete_binding');

INSERT IGNORE INTO conditions
(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
 ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(13,1,183023,0,0,31,0,3,92330,0,0,0,'','Eject Soul targets the Soul of Socrethar'),
(13,7,184053,0,0,31,0,3,92330,0,0,0,'','Fel Barrier targets the Soul of Socrethar');

-- Eligible players receive the weekly Tome roll from the original trophies on all four raid modes.
UPDATE gameobject_loot_template SET Chance=100,QuestRequired=1,LootMode=23
WHERE Entry=243568 AND Item=127115 AND Reference=0 AND Currency=0;
