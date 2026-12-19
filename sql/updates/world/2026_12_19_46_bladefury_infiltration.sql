-- Restore the two original goober objectives at their Talador quest POIs.
-- 40501 is a retired duplicate without an authored starter in TDB 735.00.
DELETE FROM `creature_queststarter` WHERE `id`=90233 AND `quest`=40501;

INSERT IGNORE INTO `gameobject`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
 `orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES
(25394104,239978,1116,6662,7389,1,1,'',4316,1610,123.10,0,0,0,0,1,120,255,1),
(25394105,240010,1116,6662,7389,1,1,'',4212,1718,146.72,0,0,0,0,1,120,255,1);

UPDATE `gameobject_template` SET `ScriptName`='go_bladefury_infiltration'
WHERE `entry` IN (239978,240010) AND `type`=10 AND `Data1`=37837 AND COALESCE(`ScriptName`,'')='';

UPDATE `creature_template` SET `ScriptName`='npc_bladefury_khadgar'
WHERE `entry`=90233 AND COALESCE(`AIName`,'')='' AND COALESCE(`ScriptName`,'')='';

UPDATE `creature_template` SET `ScriptName`='BladefuryGuideAI'
WHERE `entry`=90138 AND COALESCE(`AIName`,'')='' AND COALESCE(`ScriptName`,'')='';

UPDATE `creature_template` SET `ScriptName`='npc_bladefury_guard'
WHERE `entry` IN (85450,85454,85455,85456,85457,85458,85459,85460)
  AND COALESCE(`AIName`,'')='' AND COALESCE(`ScriptName`,'')='';

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(179738,'spell_bladefury_cover'),
(179792,'spell_bladefury_assassinate'),
(179822,'spell_bladefury_alarm');

-- Native TELEPORT_L (effect 0) uses TARGET_DEST_DB.
INSERT IGNORE INTO `spell_target_position`
(`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`)
VALUES (179868,1116,4161.5,1814,121.90,0.12);
