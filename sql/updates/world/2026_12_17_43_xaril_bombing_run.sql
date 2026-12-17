-- Awakened Xaril starts the story at the chamber. Klaxxi'vess handles the return and the daily.
UPDATE quest_template_addon SET PrevQuestID=31018 WHERE ID=31211 AND PrevQuestID=0;
UPDATE quest_template_addon SET PrevQuestID=31211,RequiredMinRepFaction=1337,RequiredMinRepValue=21000
WHERE ID=31216 AND PrevQuestID=0 AND RequiredMinRepFaction=0;
INSERT IGNORE INTO creature_queststarter (id,quest) VALUES (63606,31211);
DELETE FROM creature_queststarter WHERE id=62151 AND quest=31211;
INSERT IGNORE INTO creature_questender (id,quest) VALUES (63606,31018);

UPDATE creature_template SET ScriptName='npc_xaril_questgiver',npcflag=npcflag|3
WHERE entry IN(62151,63606) AND ScriptName IN('','npc_xaril_questgiver');
UPDATE creature_template SET VehicleId=2325,spell1=124201,spell2=126308,spell3=IF(entry=63779,124206,0),ScriptName='npc_xaril_flyer'
WHERE entry IN(63675,63779) AND VehicleId IN(0,2325) AND ScriptName IN('','npc_xaril_flyer');

INSERT IGNORE INTO gossip_menu_option (MenuID,OptionID,OptionNpc,OptionText,OptionBroadcastTextID,VerifiedBuild)
VALUES (54897,0,0,'',63597,26972);
INSERT IGNORE INTO spell_target_position
    (id,target_map,target_position_x,target_position_y,target_position_z,target_orientation)
VALUES (124435,870,125,3230,215.649,4.9);

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName)
VALUES (124256,'spell_xaril_launch'),(124435,'spell_xaril_launch'),
       (124201,'spell_xaril_choose_impact'),(126308,'spell_xaril_choose_impact'),
       (124205,'spell_xaril_toxin'),(126310,'spell_xaril_toxin'),
       (128620,'spell_xaril_toxin'),(124206,'spell_xaril_return');
