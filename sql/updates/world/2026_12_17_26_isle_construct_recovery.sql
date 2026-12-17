UPDATE creature_template
SET ScriptName='npc_iot_construct_site', npcflag=npcflag|16777216
WHERE entry IN(69287,69288,69289,69290,69688,69693,69695,69697)
    AND AIName='' AND ScriptName IN('','npc_iot_construct_site');

UPDATE creature_template SET ScriptName='npc_iot_construct_return'
WHERE entry IN(69439,69440,69441,69442,69691,69692,69694,69698)
    AND AIName='' AND ScriptName IN('','npc_iot_construct_return');

-- The buried actor sits below the surface in the NPC seat of an invisible vehicle.
UPDATE creature_template SET VehicleId=2678 WHERE entry=69690 AND VehicleId=0;
UPDATE creature_template SET unit_flags=unit_flags|33554432 WHERE entry IN(69291,69690);

INSERT IGNORE INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,MovementType,spawndist)
VALUES (581725,69693,1064,6507,6580,5893.69,5829.86,21.4468,3.0466,0,0),
       (581726,69690,1064,6507,6580,5632.64,5439.65,2.03028,5.79384,0,0),
       (581727,69695,1064,6507,6580,5655.45,5497.96,3.74057,3.0466,1,5),
       (581728,69697,1064,6507,6580,6163.94,5727.81,6.41202,1.49003,0,0);

UPDATE creature SET MovementType=1,spawndist=4 WHERE guid=218330 AND id=69290 AND map=1064 AND MovementType=0;

INSERT IGNORE INTO vehicle_template_accessory
    (EntryOrAura,accessory_entry,seat_id,offsetX,offsetY,offsetZ,offsetO,minion,description,summontype,summontimer)
SELECT 69690,69688,seat_id,offsetX,offsetY,offsetZ,offsetO,minion,'Buried Silver Covenant construct',summontype,summontimer
FROM vehicle_template_accessory WHERE EntryOrAura=69291 AND accessory_entry=69288 AND seat_id=0;

DELETE duplicate FROM creature duplicate
JOIN creature surface ON surface.guid=218583 AND surface.id=69291 AND surface.map=1064
JOIN vehicle_template_accessory seat ON seat.EntryOrAura=surface.id AND seat.accessory_entry=69288 AND seat.seat_id=0
WHERE duplicate.guid=218584 AND duplicate.id=69288 AND duplicate.map=1064;

INSERT IGNORE INTO creature_template_addon (entry,bytes1,auras)
VALUES (69287,7,'136643'),(69288,0,'136643'),(69693,7,'136643'),(69688,0,'136643');

INSERT IGNORE INTO npc_spellclick_spells (npc_entry,spell_id,cast_flags,user_type,add_npc_flag)
VALUES (69287,104080,1,0,1),(69288,104080,1,0,1),(69289,104080,1,0,1),(69290,104080,1,0,1),
       (69688,104080,1,0,1),(69693,104080,1,0,1),(69695,104080,1,0,1),(69697,104080,1,0,1),
       (69291,46598,1,0,0),(69690,46598,1,0,0);

UPDATE npc_spellclick_spells SET add_npc_flag=0 WHERE npc_entry IN(69291,69690) AND spell_id=46598;

INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,Comment)
VALUES (18,69291,46598,0,31,0,3,69288,'Only the buried Sunreaver construct boards the server vehicle'),
       (18,69690,46598,0,31,0,3,69688,'Only the buried Silver Covenant construct boards the server vehicle'),
       (18,69287,104080,0,9,0,32255,0,'De-Constructed - disabled Sunreaver construct'),
       (18,69288,104080,0,9,0,32255,0,'De-Constructed - buried Sunreaver construct'),
       (18,69289,104080,0,9,0,32255,0,'De-Constructed - malfunctioning Sunreaver construct'),
       (18,69290,104080,0,9,0,32255,0,'De-Constructed - distressed Sunreaver construct'),
       (18,69688,104080,0,9,0,32537,0,'De-Constructed - buried Silver Covenant construct'),
       (18,69693,104080,0,9,0,32537,0,'De-Constructed - disabled Silver Covenant construct'),
       (18,69695,104080,0,9,0,32537,0,'De-Constructed - distressed Silver Covenant construct'),
       (18,69697,104080,0,9,0,32537,0,'De-Constructed - malfunctioning Silver Covenant construct'),
       (13,1,136994,0,31,0,3,69287,'Recover at the disabled Sunreaver construct'),
       (13,1,136996,0,31,0,3,69288,'Recover at the buried Sunreaver construct'),
       (13,1,136997,0,31,0,3,69289,'Recover at the malfunctioning Sunreaver construct'),
       (13,1,136998,0,31,0,3,69290,'Recover at the distressed Sunreaver construct'),
       (13,1,137672,0,31,0,3,69688,'Recover at the buried Silver Covenant construct'),
       (13,1,137688,0,31,0,3,69693,'Recover at the disabled Silver Covenant construct'),
       (13,1,137695,0,31,0,3,69695,'Recover at the distressed Silver Covenant construct'),
       (13,1,137701,0,31,0,3,69697,'Recover at the malfunctioning Silver Covenant construct');

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName)
VALUES (136994,'spell_iot_recover_construct'),(136996,'spell_iot_recover_construct'),
       (136997,'spell_iot_recover_construct'),(136998,'spell_iot_recover_construct'),
       (137672,'spell_iot_recover_construct'),(137688,'spell_iot_recover_construct'),
       (137695,'spell_iot_recover_construct'),(137701,'spell_iot_recover_construct');
