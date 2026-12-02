-- Restore the Twilight Ridge patrol, sourced from the local 4.3.4 TDB and checked against the modern spawn.
-- The scripts preserve the existing 11090 item and native 41291/41340 effects.
START TRANSACTION;
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,spawntimesecs,MovementType)
VALUES (480400,22357,530,3518,3764,1,1,-1470.79,9695.28,201.915,2.14272,300,2);
INSERT INTO creature_addon (guid,path_id,bytes2) VALUES (480400,4804000,1);
INSERT INTO creature_template_movement (CreatureId,Ground,Swim,Flight,Random) VALUES (22357,1,0,0,0);
UPDATE creature_template SET AIName='SmartAI',ScriptName='npc_rethhedron_the_subduer' WHERE entry=22357 AND AIName='' AND ScriptName='';
UPDATE creature_template SET AIName='SmartAI',flags_extra=flags_extra|128 WHERE entry=23416 AND AIName='' AND ScriptName='';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (41291,'spell_rethhedron_soul_cannon'),(41340,'spell_rethhedron_quest_credit');
INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_chance,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,target_type,comment) VALUES
(22357,0,0,0,0,50,15000,20000,15000,20000,1,0,0,1,'Reth''hedron - In Combat - Taunt the cannon user'),
(22357,0,1,0,0,100,3000,5000,3000,5000,11,41280,64,2,'Reth''hedron - In Combat - Native Shadow Bolt'),
(22357,0,2,0,0,100,12000,16000,12000,16000,11,41281,0,2,'Reth''hedron - In Combat - Native Cripple'),
(23416,0,0,0,8,100,41283,0,0,0,11,41284,0,1,'Reth''hedron''s Target - On Abyssal Toss - Native Abyssal Impact');
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(22,1,22357,0,0,1,1,41291,0,0,0,0,'','Reth''hedron taunts only once the Soul Cannon aura is present'),
(13,3,41284,0,0,31,0,3,23416,0,1,0,'','The original Abyssal Impact does not displace its own visual target');
INSERT INTO waypoint_data (id,point,position_x,position_y,position_z,entry) VALUES
(4804000,1,-1470.79,9695.28,201.915,22357),
(4804000,2,-1463.57,9667.4,201.119,22357),
(4804000,3,-1435.97,9657.15,201.447,22357),
(4804000,4,-1413.26,9667.89,200.982,22357),
(4804000,5,-1402.25,9689.2,200.954,22357),
(4804000,6,-1414.64,9716.7,202.204,22357),
(4804000,7,-1441.11,9724.78,200.454,22357),
(4804000,8,-1461.79,9742.57,200.447,22357),
(4804000,9,-1469.65,9771.82,199.987,22357),
(4804000,10,-1469.75,9806.64,201.135,22357),
(4804000,11,-1502.84,9806.93,199.243,22357),
(4804000,12,-1514.05,9782.88,199.05,22357),
(4804000,13,-1507.74,9758.24,200.876,22357),
(4804000,14,-1497.91,9735.08,200.83,22357),
(4804000,15,-1479.92,9715.55,200.603,22357);

INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `comment`) VALUES
(22357,0,0,"What do you hope to accomplish from this, insect?",14,0,100,0,0,0,21556,"Reth'hedron the Subduer"),
(22357,0,1,"I WILL CRUSH YOU LIKE A GNAT!",14,0,100,0,0,0,21557,"Reth'hedron the Subduer"),
(22357,0,2,"You cannot stop us!",14,0,100,0,0,0,21558,"Reth'hedron the Subduer"),
(22357,0,3,"You are making me angry, mortal!",14,0,100,0,0,0,21559,"Reth'hedron the Subduer"),
(22357,0,4,"I will break you in two! Relent, fool!",14,0,100,0,0,0,21560,"Reth'hedron the Subduer"),
(22357,0,5,"Flee now while you still have your life!",14,0,100,0,0,0,21561,"Reth'hedron the Subduer"),
(22357,1,0,"You will regret this, mortal! Reth'hedron will return... I will have my vengeance!",14,0,100,53,0,0,21606,"Reth'hedron the Subduer");
COMMIT;
