-- Legion 7.3.5 Sar'this begins the shared ritual only for an active accepted quest.
-- Path, broadcasts and event locations recovered from TrinityCore 3.3.5, 2020_08_02_31_world.sql.
START TRANSACTION;
UPDATE creature_template SET gossip_menu_id=8725,ScriptName='npc_sar_this_ritual',flags_extra=flags_extra|512
WHERE entry=23093 AND gossip_menu_id=0 AND AIName='' AND ScriptName='';
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
    ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(15,8725,0,0,0,9,0,11089,0,0,0,0,'','Sar''this offers the ritual during The Soul Cannon of Reth''hedron');
INSERT INTO spell_target_position (id,target_map,target_position_x,target_position_y,target_position_z,target_orientation) VALUES
(40164,530,-2466.6,4699.98,156.65,0);
INSERT INTO event_scripts (id,delay,command,datalong,datalong2,dataint,x,y,z,o) VALUES
(14856,6,10,23096,120000,0,-2482.2688,4661.7217,161.50037,0.94247),
(14857,6,10,23097,120000,0,-2443.984,4634.1143,158.27632,1.04719),
(14858,6,10,23098,120000,0,-2385.025,4552.593,165.76314,2.14675),
(14859,6,10,23099,120000,0,-2425.9739,4444.5195,167.24365,1.88495),
(14860,0,10,23100,120000,0,-2470.5989,4700.025,155.98538,3.15904);
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,spawntimesecs) VALUES
(480399,23102,530,3519,3692,1,1,-2384.9758,4552.5883,165.7732,0.24434,300);

INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextId`,`comment`) VALUES
(23093,0,0,"So my blood was not a sufficient payment, eh? Fine, let us recover your arcane essence. After this, I owe Balthas nothing.",12,0,100,1,0,0,20913,"Sar'this"),
(23093,1,0,"%s places a fetish at the ritual pile.",16,0,100,16,0,0,20914,"Sar'this"),
(23093,2,0,"The process is arduous. We must first summon forth acolytes of the elements. You must then destroy these acolytes so that my minions can make preparations.",12,0,100,0,0,0,20915,"Sar'this"),
(23093,3,0,"Well done!  Let's continue.",12,0,100,1,0,0,20916,"Sar'this"),
(23093,4,0,"Prepare yourself! The acolyte of water is soon to come...",12,0,100,0,0,0,20917,"Sar'this"),
(23093,5,0,"Come forth, acolyte of earth!",12,0,100,0,0,0,20918,"Sar'this"),
(23093,6,0,"Fire, show yourself!",12,0,100,0,0,0,20919,"Sar'this"),
(23093,7,0,"Now we call forth the arcane acolyte.",12,0,100,0,0,0,20920,"Sar'this"),
(23093,8,0,"It is yours my Lord!",12,0,100,0,0,0,20971,"Sar'this"),
(23100,0,0,"I require your life essence to maintain my existence in this realm.",12,0,100,0,0,0,20970,"Flawless Arcane Elemental");

INSERT INTO `waypoints` (`entry`,`pointid`,`position_x`,`position_y`,`position_z`,`point_comment`) VALUES
(23093,1,-2528.15,4661.22,170.58,"Sar'this"),
(23093,2,-2520.11,4665.68,170.382,"Sar'this"),
(23093,3,-2501.86,4675.29,161.372,"Sar'this"),
(23093,4,-2487.58,4686.76,155.028,"Sar'this"),
(23093,5,-2474.83,4698.74,155.344,"Sar'this"),
(23093,6,-2474.83,4698.74,155.344,"Sar'this"),
(23093,7,-2480.65,4685.96,155.49,"Sar'this"),
(23093,8,-2481.49,4672.65,158.966,"Sar'this"),
(23093,9,-2480.16,4665.24,160.284,"Sar'this"),
(23093,10,-2455.65,4662.22,159.951,"Sar'this"),
(23093,11,-2436.2,4646.31,160.228,"Sar'this"),
(23093,12,-2439.97,4639.62,158.027,"Sar'this"),
(23093,13,-2436.58,4646.84,160.297,"Sar'this"),
(23093,14,-2425.2,4648.12,160.448,"Sar'this"),
(23093,15,-2411.43,4634.77,160.39,"Sar'this"),
(23093,16,-2407.81,4627.84,160.568,"Sar'this"),
(23093,17,-2415.99,4589.04,160.548,"Sar'this"),
(23093,18,-2399.42,4581.89,164.871,"Sar'this"),
(23093,19,-2391.28,4576.64,166.057,"Sar'this"),
(23093,20,-2388.56,4568.29,164.933,"Sar'this"),
(23093,21,-2388.36,4560.49,165.417,"Sar'this"),
(23093,22,-2393.32,4546.13,165.565,"Sar'this"),
(23093,23,-2409.52,4532.03,166.061,"Sar'this"),
(23093,24,-2422.16,4505.4,166.642,"Sar'this"),
(23093,25,-2424.31,4496.46,165.468,"Sar'this"),
(23093,26,-2428.53,4482.27,167.103,"Sar'this"),
(23093,27,-2429.68,4462.26,166.145,"Sar'this"),
(23093,28,-2429.66,4482.22,167.088,"Sar'this"),
(23093,29,-2424.99,4494.94,165.455,"Sar'this"),
(23093,30,-2416.78,4520.28,166.428,"Sar'this"),
(23093,31,-2408.74,4532.46,166.077,"Sar'this"),
(23093,32,-2391.15,4550.27,165.63,"Sar'this"),
(23093,33,-2390.8,4573.16,165.876,"Sar'this"),
(23093,34,-2397.56,4580.46,165.298,"Sar'this"),
(23093,35,-2403.85,4584.2,163.669,"Sar'this"),
(23093,36,-2410.81,4584.86,160.288,"Sar'this"),
(23093,37,-2415.9,4591.78,160.632,"Sar'this"),
(23093,38,-2408.04,4624.59,160.607,"Sar'this"),
(23093,39,-2410.98,4634.52,160.351,"Sar'this"),
(23093,40,-2428.67,4652.83,160.572,"Sar'this"),
(23093,41,-2441.28,4659.46,160.626,"Sar'this"),
(23093,42,-2463.44,4662.78,159.543,"Sar'this"),
(23093,43,-2472.09,4667.23,159.414,"Sar'this"),
(23093,44,-2479.66,4675.25,158.05,"Sar'this"),
(23093,45,-2479.86,4694.21,154.879,"Sar'this"),
(23093,46,-2478.81,4698.33,154.796,"Sar'this"),
(23093,47,-2475.14,4700.05,155.206,"Sar'this"),
(23093,48,-2470.6914,4700.032,160.24997,"Sar'this");

-- Each 3.3.5 minion is matched by its exact position in the Legion world (GUIDs 42350–42353).
UPDATE creature_template SET AIName='SmartAI' WHERE entry=23094 AND AIName='' AND ScriptName='';
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
    ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(13,1,40156,0,0,31,0,3,23094,0,0,0,'condition_sarthis_minion','Essence of Wind targets the original Sar''this minion'),
(13,1,40187,0,0,31,0,3,23094,0,0,0,'condition_sarthis_minion','Essence of Water targets the original Sar''this minion'),
(13,1,40189,0,0,31,0,3,23094,0,0,0,'condition_sarthis_minion','Essence of Earth targets the original Sar''this minion'),
(13,1,40190,0,0,31,0,3,23094,0,0,0,'condition_sarthis_minion','Essence of Fire targets the original Sar''this minion');
INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_param4,target_x,target_y,target_z,target_o,comment) VALUES
(23094,0,0,0,8,0,100,0,40156,0,0,0,69,1,0,0,0,0,0,8,0,0,0,0,-2473.62,4706.47,155.42299,4.54675,"Minion of Sar'this - On Link - Move To Position"),
(23094,0,2,0,34,0,100,0,8,1,0,0,11,40193,0,0,0,0,0,19,23102,15,0,0,0,0,0,0,"Minion of Sar'this - On Reached Point 1 - Cast 'White Beam'"),
(23094,0,3,0,8,0,100,0,40187,0,0,0,69,2,0,0,0,0,0,8,0,0,0,0,-2476.07,4702.61,155.1288,1.33125,"Minion of Sar'this - On Link - Move To Position"),
(23094,0,5,0,34,0,100,0,8,2,0,0,11,40225,0,0,0,0,0,19,23102,15,0,0,0,0,0,0,"Minion of Sar'this - On Reached Point 2 - Cast 'Blue Beam'"),
(23094,0,6,0,8,0,100,0,40189,0,0,0,69,3,0,0,0,0,0,8,0,0,0,0,-2477.52,4696.75,155.09833,1.45414,"Minion of Sar'this - On Link - Move To Position"),
(23094,0,8,0,34,0,100,0,8,3,0,0,11,40227,0,0,0,0,0,19,23102,15,0,0,0,0,0,0,"Minion of Sar'this - On Reached Point 3 - Cast 'Green Beam'"),
(23094,0,9,0,8,0,100,0,40190,0,0,0,69,4,0,0,0,0,0,8,0,0,0,0,-2472.25,4694.06,155.88092,0.80424,"Minion of Sar'this - On Link - Move To Position"),
(23094,0,11,0,34,0,100,0,8,4,0,0,11,40228,0,0,0,0,0,19,23102,15,0,0,0,0,0,0,"Minion of Sar'this - On Reached Point 4 - Cast 'Red Beam'");
COMMIT;
