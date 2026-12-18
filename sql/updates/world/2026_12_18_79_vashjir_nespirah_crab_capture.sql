-- The native net enables a pickup for its own caster. The original unconditional click cast and despawn predated that receipt.
UPDATE `creature_template` SET `ScriptName`='npc_vashjir_deepseeker_crab',`npcflag`=`npcflag` & ~16777216
WHERE `entry`=41520 AND `AIName`='SmartAI' AND `ScriptName`='';

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=41520 AND `spell_id`=77684 AND `cast_flags`=3 AND `user_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid`=41520 AND `source_type`=0 AND `id`=1 AND `link`=0 AND `event_type`=73 AND `action_type`=41;

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (77682,'spell_vashjir_hurl_crab_net');
