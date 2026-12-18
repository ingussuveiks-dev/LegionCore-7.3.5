UPDATE `creature_template` SET `ScriptName` = 'npc_molten_front_crimson_lasher' WHERE `entry` = 53101;
UPDATE `creature_template` SET `ScriptName` = 'npc_molten_front_emberspit_scorpion' WHERE `entry` = 53240;
UPDATE `creature_template` SET `ScriptName` = 'npc_molten_front_ember_pool' WHERE `entry` = 53256;

DELETE FROM `spell_area` WHERE `spell` = 98212 AND `area` = 5733 AND `quest_start` = 29299;
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `classmask`,
                         `active_event`, `gender`, `autocast`, `quest_start_status`, `quest_end_status`)
VALUES (98212, 5733, 29299, 0, 0, 0, 0, 0, 2, 1, 8, 0);
