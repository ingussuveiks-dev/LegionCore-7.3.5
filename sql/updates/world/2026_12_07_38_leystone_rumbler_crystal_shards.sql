-- The same spell IDs may be used by other elementals. The hooks restrict behavior to this Rumbler and its summon.
START TRANSACTION;

UPDATE `creature_template` SET `ScriptName`='npc_highmountain_leystone_rumbler'
WHERE `entry`=103604 AND `minlevel`=110 AND `faction`=16 AND `AIName`='' AND `ScriptName`='';

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`)
VALUES (216981,'spell_highmountain_rumbler_crystal_shards'),
       (216990,'spell_highmountain_rumbler_shard_eruption');

COMMIT;
