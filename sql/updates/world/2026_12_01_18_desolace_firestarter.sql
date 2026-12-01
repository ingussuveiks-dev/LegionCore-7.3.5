-- The runestone, local arrival trigger and real invisible Disciples serve the Sargeron route.
UPDATE `gameobject_template` SET `ScriptName`='go_desolace_vortex_runestone' WHERE `entry`=195445 AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_desolace_palace_arrival' WHERE `entry`=35382 AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_desolace_disciple_of_elune' WHERE `entry`=35384 AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_desolace_wispy_vortex' WHERE `entry`=35386 AND `ScriptName`='';
UPDATE `creature_template_addon` SET `auras`=TRIM(CONCAT_WS(' ', `auras`, '67406'))
WHERE `entry`=35384 AND FIND_IN_SET('67406', REPLACE(COALESCE(`auras`, ''), ' ', ','))=0;

DELETE FROM `spell_area` WHERE `spell`=67404 AND `area`=603 AND `quest_start`=14196 AND `quest_end`=0;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`aura_spell`,`racemask`,`classmask`,`active_event`,`gender`,`autocast`,`quest_start_status`,`quest_end_status`)
VALUES (67404,603,14196,0,0,0,0,0,2,1,10,0);

DELETE FROM `spell_script_names` WHERE `spell_id`=67410 AND `ScriptName`='spell_desolace_vortex_gem';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (67410,'spell_desolace_vortex_gem');
