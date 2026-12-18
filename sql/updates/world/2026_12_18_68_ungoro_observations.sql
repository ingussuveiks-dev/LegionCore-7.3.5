-- Replace only the four placeholder lever credits with their 26972 observations.
UPDATE `gameobject_template` SET `AIName`='', `ScriptName`='go_ungoro_observation_lever'
WHERE `entry` IN (202187,202195,202196,202197) AND `type`=10 AND `AIName`='SmartGameObjectAI' AND `ScriptName`='';

DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `id`=0 AND `link`=0 AND `event_type`=64
AND `action_type`=33 AND `target_type`=7 AND (`entryorguid`,`action_param1`) IN
((202187,38358),(202195,38521),(202196,38519),(202197,38520));

-- Preserve the outdoor gorillas' combat AI. Force-reaction aura 72181 permits the observation gossip.
UPDATE `creature_template` SET `npcflag`=`npcflag` | 1, `ScriptName`='npc_ungoro_observation_gorilla'
WHERE `entry` IN (6513,6514,6516) AND `ScriptName`='';

-- Remove the Terrace-only restrictions on the excursion forms and their action bars.
DELETE FROM `spell_area` WHERE `spell` IN (72156,72165,72174,72177,72181,72188,72189) AND `area`=4382
AND `quest_start`=0 AND `quest_end`=0 AND `aura_spell`=0 AND `racemask`=0 AND `gender`=2 AND `autocast`=0;

-- Return location from TDB 735.00, followed by terrain-checked points in the four 26972 observation areas.
INSERT INTO `spell_target_position` (`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`) VALUES
(72165,1,-7101.19,-2544.36,-152.002,0),
(72241,1,-6680,-1848,-271.8,0),
(72175,1,-6690,-630,-272,0),
(72182,1,-6490,-1660,-271,0),
(72191,1,-7492.65,-1513.29,-265.952,0)
ON DUPLICATE KEY UPDATE `id`=`spell_target_position`.`id`;

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(72165,'spell_ungoro_observation_return'),
(72186,'spell_ungoro_observation_credit'),
(72188,'spell_ungoro_observation_bite'),
(72192,'spell_ungoro_observation_credit'),
(72193,'spell_ungoro_observation_credit');
