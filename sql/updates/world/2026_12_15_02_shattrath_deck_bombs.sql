UPDATE creature_template SET ScriptName='npc_shattrath_deck_bomb' WHERE entry=79443;
DELETE FROM spell_script_names WHERE (spell_id, ScriptName) IN ((169014,'spell_shattrath_pick_up_bomb'),(169016,'spell_shattrath_throw_bomb'));
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES
(169014,'spell_shattrath_pick_up_bomb'),(169016,'spell_shattrath_throw_bomb');
