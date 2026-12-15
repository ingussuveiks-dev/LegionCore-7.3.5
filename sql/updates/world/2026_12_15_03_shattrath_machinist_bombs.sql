DELETE FROM spell_script_names
WHERE (spell_id, ScriptName) IN ((168386,'spell_shattrath_lob_bomb'),(168367,'spell_shattrath_bomb_frenzy'),
    (168373,'spell_shattrath_bomb_fuse'),(168118,'spell_shattrath_machinist_bomb_damage'),
    (168126,'spell_shattrath_machinist_napalm'));

INSERT INTO spell_script_names (spell_id, ScriptName) VALUES
(168386,'spell_shattrath_lob_bomb'),
(168367,'spell_shattrath_bomb_frenzy'),
(168373,'spell_shattrath_bomb_fuse'),
(168118,'spell_shattrath_machinist_bomb_damage'),
(168126,'spell_shattrath_machinist_napalm');
