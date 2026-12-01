-- Rider on the Storm starts at the original Ruin's bunny and uses the native summon destination.
UPDATE `creature` SET `phaseMask`=`phaseMask`|2 WHERE `guid`=173518 AND `id`=35464 AND `map`=1;
DELETE FROM `creature` WHERE `guid`=176332 AND `id`=35393 AND `map`=1;
INSERT INTO `spell_target_position` (`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`)
VALUES (67504,1,-55.9497,1189.28,92.1742,0)
ON DUPLICATE KEY UPDATE `target_map`=VALUES(`target_map`),`target_position_x`=VALUES(`target_position_x`),
    `target_position_y`=VALUES(`target_position_y`),`target_position_z`=VALUES(`target_position_z`),`target_orientation`=VALUES(`target_orientation`);

UPDATE `creature_template` SET `VehicleId`=216,`spell1`=67523,`ScriptName`='npc_desolace_raging_vortex'
WHERE `entry`=35393 AND `VehicleId` IN (0,216) AND `ScriptName` IN ('','npc_desolace_raging_vortex');

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_desolace_raging_vortex_gem','spell_desolace_vortex_strike');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(67501,'spell_desolace_raging_vortex_gem'),
(67523,'spell_desolace_vortex_strike'),
(67605,'spell_desolace_vortex_strike');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (67501,67605)
AND `SourceGroup`=2 AND `ConditionTypeOrReference`=31 AND `ConditionValue1`=3 AND `ConditionValue2` IN (35464,35506);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,2,67501,0,0,31,0,3,35464,0,0,0,'','The Raging Vortex Gem activates the original Ruin starter'),
(13,2,67605,0,0,31,0,3,35506,0,0,0,'','The vortex area strike selects Nijel\'s Point defenders');

-- There are nine placed merchants and the objective requires fifteen actual deaths.
UPDATE `creature` SET `spawntimesecs`=30 WHERE `map`=1 AND `id`=35510 AND `spawntimesecs`=300
AND `guid` IN (176291,176293,176322,176323,176325,176326,176327,176333,176337);
