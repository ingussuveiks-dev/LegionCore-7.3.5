-- The shared Morkurk SmartAI keeps its existing Alliance death event.
UPDATE creature_template SET ScriptName='npc_talador_final_morkurk'
WHERE entry=80335 AND AIName='SmartAI' AND ScriptName='';

UPDATE creature_template SET ScriptName='npc_talador_final_krelas_offer'
WHERE entry=80390 AND ScriptName='';

UPDATE creature_template SET ScriptName='npc_talador_final_ally'
WHERE entry IN(80389,81500,81503,81504,81505,81507,81508,81509,81511,81512,81513) AND ScriptName='';

INSERT INTO spell_script_names(spell_id,ScriptName) VALUES
(164202,'spell_talador_final_scroll'),
(162329,'spell_talador_final_krelas'),
(162328,'spell_talador_final_krelas_summon')
ON DUPLICATE KEY UPDATE spell_id=spell_script_names.spell_id;
