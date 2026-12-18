DELETE FROM `spell_target_position` WHERE `ID` IN (134550,134562);
INSERT INTO `spell_target_position` (`ID`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`) VALUES
(134550,1062,-683,-874,-84.3994,0.65),
(134562,870,-1171.2,-625.2,22.1103,3.8);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (134550,134562) AND `ScriptName`='spell_krasarang_ogudei_portal';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(134550,'spell_krasarang_ogudei_portal'),(134562,'spell_krasarang_ogudei_portal');

-- The original below-ground placements match the Ruins of Ogudei collision on 1062.
UPDATE `gameobject` SET `map`=1062,`zoneId`=6134,`areaId`=6609 WHERE `map`=870 AND
((`guid`=76951 AND `id`=216492) OR (`guid` IN (76897,76899) AND `id`=216251) OR (`guid` IN (99020,99021) AND `id`=216249));
UPDATE `creature` SET `map`=1062,`zoneId`=6134,`areaId`=6609 WHERE `map`=870 AND
((`guid` BETWEEN 259809 AND 259832 AND `id`=68074) OR (`guid` BETWEEN 260276 AND 260283 AND `id`=68070) OR
(`guid` BETWEEN 260285 AND 260295 AND `id`=68073) OR (`guid` BETWEEN 260339 AND 260340 AND `id`=67861) OR
(`guid` BETWEEN 260341 AND 260342 AND `id`=68114) OR (`guid` BETWEEN 260343 AND 260344 AND `id`=68126) OR
(`guid` BETWEEN 260345 AND 260346 AND `id`=68308) OR (`guid` BETWEEN 260349 AND 260354 AND `id`=68061));

-- Kaelis stands at the historical quest marker. The two portal channelers use the preserved gates.
DELETE FROM `creature` WHERE (`guid`=202612188 AND `id`=68274) OR (`guid`=202612189 AND `id`=68285) OR (`guid`=202612190 AND `id`=68277);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`MovementType`) VALUES
(202612188,68274,1062,6134,6609,1,1,-681.354,-871.924,-84.381,3.74,120,0),
(202612189,68285,1062,6134,6609,1,1,-687,-876,-84.49,0.68,120,0),
(202612190,68277,870,6134,6369,1,1,-1175.8,-628,22.4775,0.94,120,0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry` IN (32120,32342,32343,32344,32345,32348)
AND `SourceGroup`=0 AND `ConditionTypeOrReference`=8 AND `ConditionValue1`=32118;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,32120,0,0,8,0,32118,0,0,0,0,'','Legacy of Ogudei after Taking Advantage'),
(19,0,32342,0,0,8,0,32118,0,0,0,0,'','The Spirit Trap after Taking Advantage'),
(19,0,32343,0,0,8,0,32118,0,0,0,0,'','Ogudei''s Lieutenants after Taking Advantage'),
(19,0,32344,0,0,8,0,32118,0,0,0,0,'','It Is a Mystery after Taking Advantage'),
(19,0,32345,0,0,8,0,32118,0,0,0,0,'','We''re Not Monsters after Taking Advantage'),
(19,0,32348,0,0,8,0,32118,0,0,0,0,'','Kick ''em While They''re Down after Taking Advantage');
