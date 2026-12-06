-- The native task uses Fishing 75, area 7847 and world state 10944.
INSERT IGNORE INTO `world_quest_update`
(`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`) VALUES
(41278,43200,10944,0,1,0,'7847',0,0);

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES (7541,1702,0,'7472',0,'Slippery Stormrays - Helmouth Shallows');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(23,7541,1702,0,0,60,0,41278,0,0,0,0,'','Slippery Stormrays - active rotation'),
(23,7541,1702,0,0,9,0,41278,0,0,0,0,'','Slippery Stormrays - current fishing task');

-- Historical map pins identify the bait islands. Use the extracted terrain for height.
INSERT IGNORE INTO `gameobject`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,
 `rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(25301200,247875,1220,7541,7847,1,1,'7472',3482.57,1865.39,2.00,0,0,0,0,1,45,255,1),
(25301201,247875,1220,7541,7847,1,1,'7472',3645.06,1853.79,2.72,0,0,0,0,1,45,255,1),
(25301202,247875,1220,7541,7847,1,1,'7472',3521.26,1818.98,1.75,0,0,0,0,1,45,255,1),
(25301203,247875,1220,7541,7847,1,1,'7472',3772.72,1813.18,2.46,0,0,0,0,1,45,255,1),
(25301204,247875,1220,7541,7847,1,1,'7472',3610.24,1784.17,3.27,0,0,0,0,1,45,255,1),
(25301205,247875,1220,7541,7847,1,1,'7472',3718.56,1760.96,0.8,0,0,0,0,1,45,255,1),
(25301206,247875,1220,7541,7847,1,1,'7472',3432.27,1737.75,0.38,0,0,0,0,1,45,255,1);

-- School locations follow the shallow sections of the original quest search area.
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`MovementType`) VALUES
(25301200,104321,1220,7541,7847,1,1,'7472',3617.06,1849.79,0.12,0,45,0),
(25301201,104321,1220,7541,7847,1,1,'7472',3543.26,1802.98,0.12,0,45,0),
(25301202,104321,1220,7541,7847,1,1,'7472',3551.26,1821.18,0.12,0,45,0),
(25301203,104321,1220,7541,7847,1,1,'7472',3586.24,1788.17,0.12,0,45,0),
(25301204,104321,1220,7541,7847,1,1,'7472',3732.56,1780.96,0.12,0,45,0);

UPDATE `creature_template`
SET `unit_flags`=`unit_flags` | 768
WHERE `entry`=104321;

UPDATE `creature_template`
SET `ScriptName`='npc_stormheim_stunned_stormray', `npcflag`=`npcflag` | 16777216, `unit_flags`=`unit_flags` | 768
WHERE `entry`=104322 AND `ScriptName`='';

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`)
VALUES (206396, 'spell_stormheim_boom_bait');
