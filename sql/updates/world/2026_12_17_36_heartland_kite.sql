-- The Halfhill Market quest POI maps to a different location than the existing Fung in the Heartland.
INSERT IGNORE INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,
 position_z,orientation,spawntimesecs,MovementType)
VALUES (14622230,57298,870,5805,5981,1,1,'',-257.0,603.0,167.548,5.70723,120,0);

INSERT IGNORE INTO npc_text (ID,Probability0,BroadcastTextID0,VerifiedBuild)
VALUES (62724,1,62724,26972),(62726,1,62726,26972);

INSERT IGNORE INTO gossip_menu (MenuID,TextID)
VALUES (54047,62724),(54048,62726);

INSERT IGNORE INTO gossip_menu_option (MenuID,OptionID,OptionNpc,OptionText,OptionBroadcastTextID,ActionMenuID,VerifiedBuild)
VALUES (54047,0,1,'I''d like to borrow one of Farmer Fung''s kites.',62725,0,26972),
(54047,1,2,'Show me where I can fly.',0,0,26972),
(54048,0,1,'I''ll take the standard red kite.',62727,0,26972),
(54048,1,1,'I''ll take the high-altitude blue kite.',62728,0,26972),
(54048,2,1,'I''ll take the swift yellow kite.',62729,0,26972),
(54048,3,1,'I''ll take the dancing green kite.',62730,0,26972);

UPDATE creature_template SET ScriptName='npc_heartland_wing_nga'
WHERE entry=60231 AND AIName='' AND ScriptName IN('','npc_heartland_wing_nga');

UPDATE creature_template SET ScriptName='npc_heartland_kite',spell1=114591,spell2=123608
WHERE entry IN(63274,63281,63283,63284) AND AIName='' AND ScriptName IN('','npc_heartland_kite');

UPDATE creature_template SET VehicleId=2311 WHERE entry=63283 AND VehicleId=0 AND ScriptName='npc_heartland_kite';

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES
(123601,'spell_heartland_borrow_kite'),(123611,'spell_heartland_borrow_kite'),
(123614,'spell_heartland_borrow_kite'),(123617,'spell_heartland_borrow_kite'),
(114591,'spell_heartland_water_bucket'),(114594,'spell_heartland_water_splash'),
(123608,'spell_heartland_kite_return');
