-- The native memory vehicle owns presentation and real objective interactions.
UPDATE creature_template SET ScriptName='npc_terokk_fall_avatar' WHERE entry=83554 AND VehicleId=3728 AND ScriptName='';
UPDATE creature_template SET AIName='',ScriptName='npc_terokk_fall_guard' WHERE entry=83647 AND AIName='SmartAI' AND ScriptName='';
UPDATE creature_template SET AIName='' WHERE entry IN(83557,83599) AND AIName='SmartAI' AND ScriptName='';
UPDATE creature_template SET ScriptName='npc_terokk_fall_ally' WHERE entry=83716 AND ScriptName='';
UPDATE gameobject_template SET ScriptName='go_terokk_fall_eye' WHERE entry=233382 AND type=10 AND ScriptName='';

-- Remove the overlapping global narrator, proximity credit and guard attempts.
DELETE FROM smart_scripts WHERE source_type=0 AND (
 (entryorguid=83557 AND id IN(0,1,2,3,4,5,6,7)) OR
 (entryorguid IN(83599,83647) AND id IN(0,1)));
DELETE FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry=83557 AND SourceGroup IN(6,7,8);

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES
(167335,'spell_terokk_fall_summon'),
(167522,'spell_terokk_fall_command'),
(167458,'spell_terokk_fall_attack'),
(167883,'spell_terokk_fall_attack'),
(167884,'spell_terokk_fall_attack'),
(167885,'spell_terokk_fall_attack');
