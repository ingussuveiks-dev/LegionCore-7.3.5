-- Restore the Legion spells and let the scoped AI admit the actual approaching player.
UPDATE gameobject_template SET Data2=0,Data3=68189,ScriptName='go_azshara_frost_trial_trap'
WHERE entry=195651 AND type=6 AND Data3 IN(329662,68189) AND ScriptName IN('','go_azshara_frost_trial_trap');
UPDATE gameobject_template SET Data2=0,Data3=66746,ScriptName='go_azshara_frost_trial_trap'
WHERE entry=195345 AND type=6 AND Data3 IN(329610,66746) AND ScriptName IN('','go_azshara_frost_trial_trap');

UPDATE gameobject SET spawntimesecs=8 WHERE map=1 AND areaId=5333 AND id=195651
    AND guid IN(663034,663035,663036,663037,663038,663039,663040,663041,663042,663043,663044,
        663045,663046,663047,663048,663049,663050,663051,663052,25663045,25663046,25663047);

UPDATE creature_template SET AIName='',ScriptName='npc_azshara_frost_eye'
WHERE entry=35064 AND AIName='SmartAI' AND ScriptName='';
UPDATE creature_template SET ScriptName='npc_azshara_frost_burst'
WHERE entry=35076 AND AIName='' AND ScriptName='';

DELETE FROM spell_script_names WHERE (spell_id,ScriptName) IN
    ((66743,'spell_azshara_frost_burst'),(68189,'spell_azshara_frost_pickup'),(68189,'spell_azshara_frost_essence'),
     (66731,'spell_azshara_frostburn'),(69888,'spell_azshara_frost_essence_loss'));
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES
    (66743,'spell_azshara_frost_burst'),(68189,'spell_azshara_frost_pickup'),(68189,'spell_azshara_frost_essence'),
    (66731,'spell_azshara_frostburn'),(69888,'spell_azshara_frost_essence_loss');

INSERT IGNORE INTO spell_area
    (spell,area,quest_start,quest_end,aura_spell,racemask,classmask,active_event,gender,autocast,quest_start_status,quest_end_status)
VALUES (68189,5333,0,0,0,0,0,0,2,0,0,0);
