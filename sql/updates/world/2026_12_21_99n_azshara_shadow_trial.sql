-- Restore the native start and rune spells on the original placed objects.
UPDATE gameobject_template
SET type=22,Data0=69872,Data1=0,Data2=0,Data3=0,Data4=1,Data5=0,Data10=0,ScriptName='go_azshara_shadow_trial'
WHERE entry=201597 AND type IN(2,22) AND ScriptName IN('','SmartGameObjectAI','go_azshara_shadow_trial');

UPDATE gameobject_template SET Data2=0,Data3=68242,Data4=0,ScriptName='go_azshara_shadow_trial'
WHERE entry=195661 AND type=6 AND Data3 IN(0,68242) AND ScriptName IN('','go_azshara_shadow_trial');

UPDATE creature_template SET AIName='',ScriptName='npc_azshara_weeping_soul'
WHERE entry=35913 AND AIName='SmartAI' AND ScriptName='';

DELETE FROM smart_scripts WHERE (source_type,entryorguid,id,event_type,action_type) IN
    ((0,35913,0,25,49),(0,35913,1,38,37),(0,35913,2,61,33),(0,36337,0,38,80),
     (0,734363,0,75,45),(0,734363,1,61,11),(0,734363,2,61,41),(1,201597,0,62,45));
DELETE FROM smart_scripts WHERE source_type=9 AND entryorguid=3633700 AND action_type=12 AND action_param1=35913;
DELETE FROM creature WHERE map=1 AND areaId=4800 AND id=734363 AND guid BETWEEN 146771356 AND 146771386;

UPDATE quest_objectives SET Amount=1 WHERE ID=267457 AND QuestID=24479 AND ObjectID=36345 AND Amount=20;

DELETE FROM spell_script_names WHERE (spell_id,ScriptName) IN
    ((68233,'spell_azshara_shadow_summon'),(68242,'spell_azshara_shadow_rune'),(69862,'spell_azshara_shadow_bait'),
     (69863,'spell_azshara_shadow_pursuit'),(69872,'spell_azshara_shadow_begin'),
     (69881,'spell_azshara_shadow_missile'),(69883,'spell_azshara_shadow_consume'));
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES
    (68233,'spell_azshara_shadow_summon'),(68242,'spell_azshara_shadow_rune'),(69862,'spell_azshara_shadow_bait'),
    (69863,'spell_azshara_shadow_pursuit'),(69872,'spell_azshara_shadow_begin'),
    (69881,'spell_azshara_shadow_missile'),(69883,'spell_azshara_shadow_consume');

INSERT IGNORE INTO spell_area
    (spell,area,quest_start,quest_end,aura_spell,racemask,classmask,active_event,gender,autocast,quest_start_status,quest_end_status)
VALUES (69862,4800,0,0,0,0,0,0,2,0,0,0),(69863,4800,0,0,0,0,0,0,2,0,0,0);
