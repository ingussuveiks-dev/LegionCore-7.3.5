-- The native ground-target whistle retains its condition rows for the ogre pair.
START TRANSACTION;

UPDATE `creature_template` SET `ScriptName`='npc_rexxar_quest_spirit'
WHERE `entry`=22023 AND `AIName`='SmartAI' AND `ScriptName`='';

-- This old summon has no existing 2202300 sequence. The spell's registered
-- flight now consumes the same native hit and binds the actual player attempt.
DELETE FROM `spell_scripts` WHERE `id`=38173 AND `effIndex`=0 AND `command`=10 AND `datalong`=22023;
DELETE FROM `smart_scripts`
WHERE `entryorguid`=22023 AND `source_type`=0 AND `id`=0 AND `event_type`=54 AND `action_type`=80 AND `action_param1`=2202300;
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (38173,'spell_rexxars_whistle');

COMMIT;
