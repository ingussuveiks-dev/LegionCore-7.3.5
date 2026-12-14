-- Catapult and portal locations come from the WoD Gordal Fortress placements.
UPDATE `gameobject_template` SET `ScriptName`='go_talador_gordal_catapult'
WHERE `entry`=230978 AND `type`=10 AND `data10`=162515 AND `ScriptName`='';
UPDATE `gameobject_template` SET `size`=1,`ScriptName`='go_talador_gordal_portal'
WHERE `entry` IN(235824,231105) AND `type`=22 AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_talador_gordal_gate_mage'
WHERE `entry` IN(80412,80615) AND `AIName`='SmartAI' AND `ScriptName`='';

INSERT IGNORE INTO `gameobject`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(146980560,230978,1116,6662,7176,1,1,'4212 4221',1727.84,1854,261.953,2.19049,SIN(2.19049/2),COS(2.19049/2),180,255,1),
(146980561,230978,1116,6662,7176,1,1,'4212 4221',1692.38,1929.45,229.428,1.66125,SIN(1.66125/2),COS(1.66125/2),180,255,1),
(146980562,230978,1116,6662,7176,1,1,'4212 4221',1686.11,2043.75,166.486,1.73958,SIN(1.73958/2),COS(1.73958/2),180,255,1),
(146980563,235824,1116,6662,7131,1,1,'4221',1657.76,1742.32,300.788,5.68452,SIN(5.68452/2),COS(5.68452/2),180,255,1),
(146980564,231105,1116,6662,7131,1,1,'4212',1668.67,1709.96,297.93,2.11023,SIN(2.11023/2),COS(2.11023/2),180,255,1);

-- Keep the existing objective's display and store individual marks in each active quest log.
INSERT IGNORE INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`StorageIndex`,`ObjectID`,`Amount`,`Flags`,`Description`,`VerifiedBuild`) VALUES
(1498320,34879,2,3,230978,7,12,'Gordal catapult interaction record',0),
(1498321,34913,2,3,230978,7,12,'Gordal catapult interaction record',0);

INSERT IGNORE INTO `spell_target_position`
(`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`) VALUES
(162394,1116,1630.2,1745.43,309.246,3.56833),(162792,1116,1666.69,1675.32,304.048,4.8129);
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(162394,'spell_talador_gordal_portal_credit'),(162792,'spell_talador_gordal_portal_credit');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `event_type`=19 AND `action_type`=33 AND `action_param1`=80399
  AND ((`entryorguid`=80396 AND `event_param1`=34879) OR (`entryorguid`=80607 AND `event_param1`=34913));
UPDATE `smart_scripts` SET `event_type`=38,`event_param1`=1,`event_param2`=1
WHERE `source_type`=0 AND `id`=0 AND `event_type`=10 AND `action_type`=80
  AND ((`entryorguid`=80412 AND `action_param1`=8041200) OR (`entryorguid`=80615 AND `action_param1`=8061500));
UPDATE `smart_scripts` SET `action_param3`=0 WHERE `source_type`=9 AND `entryorguid`=8041200 AND `id`=2
  AND `action_type`=53 AND `action_param2`=80412;
DELETE FROM `smart_scripts` WHERE `source_type`=9 AND
  ((`entryorguid`=8041200 AND ((`id`=0 AND `action_type`=33) OR (`id`=6 AND `action_type`=62) OR (`id`=7 AND `action_type`=33))) OR
   (`entryorguid`=8061500 AND ((`id`=0 AND `action_type`=33) OR (`id`=8 AND `action_type`=33) OR
     (`id`=9 AND `action_type`=41) OR (`id`=10 AND `action_type`=62))));

-- Krelas stays at the end of his actual route. The portal presentation runs on waypoint arrival.
DELETE FROM `smart_scripts` WHERE `source_type`=9 AND `entryorguid`=8041200 AND
  ((`id`=3 AND `action_type`=54) OR (`id`=4 AND `action_type`=11 AND `action_param1`=215046) OR
   (`id`=5 AND `action_type`=1) OR (`id`=8 AND `action_type`=55));
INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_chance`,`event_param1`,`event_param2`,`action_type`,`action_param1`,`target_type`,`comment`) VALUES
(80412,0,1,2,40,100,2,80412,101,0,1,'Krelas - settle beside the portal on reaching the last waypoint'),
(80412,0,2,3,61,100,0,0,11,215046,1,'Krelas - cast at the actual portal'),
(80412,0,3,0,61,100,0,0,1,1,1,'Krelas - announce the portal');
