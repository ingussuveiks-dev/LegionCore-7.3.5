-- The original commander placements locate the wrecks. Restore their native
-- controller so the tank and commander spawn in their existing NPC seats.
UPDATE creature SET id=45527, modelid=14501
WHERE guid IN(153958,153959,153960,153961,153962,153963) AND id=45524 AND map=0;

UPDATE creature_template
SET ScriptName='npc_siege_tank_rescue_controller', unit_flags=unit_flags|33555200
WHERE entry=45527 AND VehicleId=1116 AND AIName='' AND ScriptName IN('','npc_siege_tank_rescue_controller');

UPDATE creature_template
SET ScriptName='npc_siege_tank_rescue_commander', gossip_menu_id=45714, npcflag=npcflag|1, unit_flags=unit_flags|770
WHERE entry=45524 AND AIName='' AND ScriptName IN('','npc_siege_tank_rescue_commander');

-- Accessory loading needs the ride record. Direct spellclick is only ever
-- relevant to the two original NPC passengers.
UPDATE npc_spellclick_spells SET add_npc_flag=0 WHERE npc_entry=45527 AND spell_id=46598;
INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,Comment)
VALUES (18,45527,46598,0,31,0,3,45526,0,0,'Only the Highbank Siege Tank uses controller seat 0'),
       (18,45527,46598,1,31,0,3,45524,0,0,'Only the Siege Tank Commander uses controller seat 1'),
       (15,45714,0,0,9,0,27468,0,0,0,'Siege Tank Rescue - the player has accepted the defense'),
       (15,45714,0,0,2,0,61282,1,0,0,'Siege Tank Rescue - the player is carrying the provided parts'),
       (15,45714,0,0,41,0,27468,45581,1,1,'Siege Tank Rescue - the defense has not been credited');

-- Use the captured commander greeting and spare-parts response.
INSERT IGNORE INTO npc_text (ID,Probability0,BroadcastTextID0) VALUES (45714,1,45714);
INSERT IGNORE INTO gossip_menu (MenuID,TextID) VALUES (45714,45714);
INSERT IGNORE INTO gossip_menu_option (MenuID,OptionID,OptionNpc,OptionText,OptionBroadcastTextID)
VALUES (45714,0,0,'',45717);
