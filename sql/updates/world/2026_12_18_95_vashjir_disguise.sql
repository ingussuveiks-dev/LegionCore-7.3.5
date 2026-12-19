-- Restore the two Put It On presentation destinations and require the story event.
INSERT IGNORE INTO `spell_target_position` (`ID`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`) VALUES
(77986,0,-6889.26,5971.13,-765.171,0),
(78112,0,-6559.29,6134.96,-671.05,0);

UPDATE `quest_template_addon` SET `SpecialFlags`=`SpecialFlags` | 2 WHERE `ID` IN (25987,25988);

UPDATE `creature_template` SET `ScriptName`='npc_vashjir_disguise_engineer'
WHERE `entry` IN (41666,41669) AND `ScriptName`='';

UPDATE `creature_template` SET `ScriptName`='npc_vashjir_disguise_avatar'
WHERE `entry`=41814 AND `ScriptName`='';
