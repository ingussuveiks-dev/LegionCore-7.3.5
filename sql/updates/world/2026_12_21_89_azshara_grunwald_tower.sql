-- Slinky's original readiness choice is available only during the assassination.
UPDATE creature_template SET gossip_menu_id=10846, ScriptName='npc_azshara_grunwald_slinky'
WHERE entry=36729 AND gossip_menu_id=0 AND AIName='' AND ScriptName='';

UPDATE creature_template SET ScriptName='npc_azshara_grunwald_parachute'
WHERE entry=36761 AND AIName='' AND ScriptName='';

UPDATE creature_template SET ScriptName='npc_azshara_grunwald_rappel_seat'
WHERE entry IN(36716,36718,36720,36753,36754,36755) AND AIName='' AND ScriptName='';

INSERT IGNORE INTO npc_text (ID,Probability0,BroadcastTextID0,VerifiedBuild)
VALUES (36643,1,36643,0);

INSERT IGNORE INTO gossip_menu (MenuID,TextID) VALUES (10846,36643);

INSERT IGNORE INTO gossip_menu_option (MenuID,OptionID,OptionNpc,OptionText,OptionBroadcastTextID,VerifiedBuild)
VALUES (10846,0,0,'',36644,0);

INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
     ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES
    (15,10846,0,0,0,9,0,14464,0,0,0,0,'','Slinky - Active assassination'),
    (15,10846,0,0,1,28,0,14464,0,0,0,0,'','Slinky - Return to the tower with the head'),
    (13,2,69177,0,0,31,0,3,36707,0,0,0,'','Tighten Cord I - Player cord anchor'),
    (13,2,69249,0,0,31,0,3,36738,0,0,0,'','Tighten Cord II - Slinky cord anchor'),
    (13,1,69185,0,0,31,0,3,36716,0,0,0,'','Grappling Gun - First rappel seat'),
    (13,1,69213,0,0,31,0,3,36716,0,0,0,'','Rappel I - Player seat'),
    (13,1,69213,0,1,31,0,3,36753,0,0,0,'','Rappel I - Slinky seat'),
    (13,1,69214,0,0,31,0,3,36718,0,0,0,'','Rappel II - Player seat'),
    (13,1,69214,0,1,31,0,3,36754,0,0,0,'','Rappel II - Slinky seat'),
    (13,1,69215,0,0,31,0,3,36720,0,0,0,'','Rappel III - Player seat'),
    (13,1,69215,0,1,31,0,3,36755,0,0,0,'','Rappel III - Slinky seat');

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName)
VALUES
    (69177,'spell_azshara_grunwald_cord'),(69249,'spell_azshara_grunwald_cord'),(69185,'spell_azshara_grunwald_grapple'),
    (69213,'spell_azshara_grunwald_rappel'),(69214,'spell_azshara_grunwald_rappel'),(69215,'spell_azshara_grunwald_rappel');

INSERT IGNORE INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,BroadcastTextID,comment)
VALUES
    (36729,0,0,'',12,0,100,36641,'Slinky - Follow my lead'),
    (36729,1,0,'',12,0,100,36645,'Slinky - Arm the explosives'),
    (36729,2,0,'',12,0,100,36646,'Slinky - Ready to leave'),
    (36729,3,0,'',12,0,100,36647,'Slinky - Board the parachute');

-- Put the original scripted charge next to the tower's final landing.
INSERT IGNORE INTO spell_target_position
    (id,target_map,target_position_x,target_position_y,target_position_z,target_orientation)
VALUES (69265,1,2867.94,-4027.16,179.861,0);
