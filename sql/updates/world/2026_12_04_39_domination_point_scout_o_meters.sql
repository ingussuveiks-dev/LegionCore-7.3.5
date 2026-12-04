-- Restore the three original Operation: Shieldwall scout playbacks.
START TRANSACTION;
UPDATE `creature_template` SET `ScriptName`='npc_krasarang_siege_scout'
  WHERE `entry` IN(67544,67546,67547) AND `AIName`='SmartAI' AND `ScriptName`='';

INSERT IGNORE INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(910930,67544,870,6134,6612,1,5,-2235.27,2406.63,1.42377,3.08269,120),
(910931,67546,870,6134,6612,1,5,-2016.67,2441.67,3.59572,4.01574,120),
(910932,67547,870,6134,6612,1,5,-1879.17,2357.29,14.7826,3.94584,120);

INSERT IGNORE INTO `spell_scene` (`SceneScriptPackageID`,`MiscValue`,`PlaybackFlags`,`CustomDuration`,`ScriptName`,`comment`) VALUES
(273,117,0,0,'scene_krasarang_siege_scout','Domination Point demolisher detonation'),
(274,118,0,0,'scene_krasarang_siege_scout','Domination Point wolves distraction'),
(280,123,0,0,'scene_krasarang_siege_scout','Domination Point bomb stockpile');

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(133245,'spell_krasarang_siege_scout_credit'),(133257,'spell_krasarang_siege_scout_credit'),(133337,'spell_krasarang_siege_scout_credit');
COMMIT;
