-- Grommashar uses the two normal-scenario routes and the 26972 entrance.
INSERT INTO instance_template(map,parent,script,allowMount,bonusChance)
VALUES(1329,1116,'instance_grommashar',1,0)
ON DUPLICATE KEY UPDATE script='instance_grommashar',allowMount=1;
UPDATE scenario_data SET DifficultyID=12,Team=469,LfgDungeonID=855 WHERE MapID=1329 AND ScenarioID=508;
UPDATE scenario_data SET DifficultyID=12,Team=67,LfgDungeonID=856 WHERE MapID=1329 AND ScenarioID=509;
INSERT IGNORE INTO lfg_entrances(dungeonId,name,position_x,position_y,position_z,orientation) VALUES
(855,'Grommashar - Alliance',2288.731,5077.1392,207.2354,2.556544),
(856,'Grommashar - Horde',2288.731,5077.1392,207.2354,2.556544);

-- Keep the measured outdoor gate geometry on the scenario copy of the terrain.
INSERT IGNORE INTO gameobject(guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state) VALUES
(146980645,233945,1329,7217,7217,4096,1,'',2255.55,5098.76,204.716,2.71914,0,0,0,1,180,255,1),
(146980646,235995,1329,7218,7218,4096,1,'',2021.73,5060.96,191.753,3.10669,0,0,0,1,180,255,1),
(146980647,233648,1329,7218,7218,4096,1,'',1816.6,5187.12,208.76,2.26893,0,0,0,1,180,255,1);

UPDATE creature_template SET ScriptName='npc_grommashar_command' WHERE entry IN(81404,81405,81414,81416) AND ScriptName='';
UPDATE creature_template SET ScriptName='npc_grommashar_combat' WHERE entry IN(82131,82132,82133) AND ScriptName='';
INSERT IGNORE INTO spell_script_names(spell_id,ScriptName) VALUES(164204,'spell_grommashar_finale'),(164208,'spell_grommashar_return');
INSERT IGNORE INTO spell_target_position(id,target_map,target_position_x,target_position_y,target_position_z,target_orientation)
VALUES(164208,1116,3645.47,5508.55,52.4881,0.596171);

-- Acceptance continues the campaign without pre-awarding the two scenario objectives.
DELETE FROM smart_scripts WHERE source_type=0 AND event_type=19 AND action_type=33 AND
 ((entryorguid=79576 AND event_param1=35169 AND action_param1 IN(81404,82133)) OR
  (entryorguid=80003 AND event_param1=35171 AND action_param1 IN(35171,81414,82133)));
