-- Keep the three original Horde beacons and their movement. The Alliance
-- counterparts use the matching client vehicle seats for their own magisters.
UPDATE creature_template
SET ScriptName='npc_iot_saurok_beacon', unit_flags=unit_flags|33554432,
    VehicleId=CASE entry WHEN 69681 THEN 2679 WHEN 69683 THEN 2681 WHEN 69685 THEN 2682 ELSE VehicleId END
WHERE entry IN(69304,69307,69308,69681,69683,69685)
    AND AIName='' AND ScriptName IN('','npc_iot_saurok_beacon');

UPDATE creature_template
SET ScriptName='npc_iot_saurok_magister', npcflag=npcflag|1
WHERE entry IN(69293,69309,69310,69682,69684,69686)
    AND AIName='' AND ScriptName IN('','npc_iot_saurok_magister');

-- The 5.4.8 capture has the Alliance magisters at these sites. Their markers
-- carry the NPCs in seat 0, as in the retained two Horde accessory rows.
INSERT IGNORE INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,MovementType,spawndist)
VALUES (581721,69681,1064,6507,6580,5853.42,5816.69,20.5192,5.02936,1,7),
       (581722,69683,1064,6507,6580,5803.62,5525.43,40.294,5.40255,0,0),
       (581723,69685,1064,6507,6580,6108.89,5535.7,68.1511,1.35419,1,7);

INSERT IGNORE INTO vehicle_template_accessory (EntryOrAura,accessory_entry,seat_id,minion,description,summontype,summontimer)
VALUES (69307,69309,0,1,'Magister Sarien at the Sunreaver beacon',8,0),
       (69681,69682,0,1,'Magister Yalis at the Kirin Tor beacon',8,0),
       (69683,69684,0,1,'Magister Lyanis at the Kirin Tor beacon',8,0),
       (69685,69686,0,1,'Magistrix Sanal at the Kirin Tor beacon',8,0);

-- These two static Horde copies are already supplied by the actual vehicles.
DELETE duplicate FROM creature duplicate
JOIN creature beacon ON beacon.map=1064 AND
    ((duplicate.guid=218389 AND duplicate.id=69293 AND beacon.guid=218360 AND beacon.id=69304) OR
     (duplicate.guid=218907 AND duplicate.id=69310 AND beacon.guid=218841 AND beacon.id=69308))
JOIN vehicle_template_accessory seat ON seat.EntryOrAura=beacon.id AND seat.accessory_entry=duplicate.id AND seat.seat_id=0
WHERE duplicate.map=1064;

-- Accessory loading requires a native ride row. Allow only the specific NPC
-- passenger and keep the vehicle off the player's spellclick menu.
INSERT IGNORE INTO npc_spellclick_spells (npc_entry,spell_id,cast_flags,user_type,add_npc_flag)
VALUES (69304,46598,1,0,0),(69307,46598,1,0,0),(69308,46598,1,0,0),
       (69681,46598,1,0,0),(69683,46598,1,0,0),(69685,46598,1,0,0);
UPDATE npc_spellclick_spells SET add_npc_flag=0
WHERE npc_entry IN(69304,69307,69308,69681,69683,69685) AND spell_id=46598;
INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,Comment)
VALUES (18,69304,46598,0,31,0,3,69293,'Only Magister Arlan rides his beacon'),
       (18,69307,46598,0,31,0,3,69309,'Only Magister Sarien rides his beacon'),
       (18,69308,46598,0,31,0,3,69310,'Only Magistrix Vesara rides her beacon'),
       (18,69681,46598,0,31,0,3,69682,'Only Magister Yalis rides his beacon'),
       (18,69683,46598,0,31,0,3,69684,'Only Magister Lyanis rides his beacon'),
       (18,69685,46598,0,31,0,3,69686,'Only Magistrix Sanal rides her beacon');
DELETE FROM npc_spellclick_spells WHERE npc_entry IN(69293,69309,69310,69682,69684,69686) AND spell_id=104080;

-- The native cloak area trigger follows the beacon.
UPDATE areatrigger_template SET HasAttached=1 WHERE entry=694 AND spellId=136627 AND customEntry=3957;
INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES (136626,'spell_iot_saurok_cloak');

INSERT IGNORE INTO npc_text (ID,Probability0,BroadcastTextID0)
VALUES (71554,1,71554),(71556,1,71556),(71560,1,71560),(71561,1,71561),(71564,1,71564),(71565,1,71565);
