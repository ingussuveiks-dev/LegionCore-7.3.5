UPDATE `creature_template` SET `ScriptName` = 'npc_molten_front_shadow_warden' WHERE `entry` = 52804;
UPDATE `gameobject_template` SET `ScriptName` = 'go_molten_front_warden_trap' WHERE `entry` = 208440;

DELETE FROM `spell_script_names` WHERE `spell_id` = 97565 AND `ScriptName` = 'spell_molten_front_capture_druid';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (97565, 'spell_molten_front_capture_druid');

DELETE FROM `spell_area` WHERE `spell` = 97561 AND `area` = 5733 AND `quest_start` = 29192;
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `classmask`,
                         `active_event`, `gender`, `autocast`, `quest_start_status`, `quest_end_status`)
VALUES (97561, 5733, 29192, 0, 0, 0, 0, 0, 2, 1, 8, 0);
