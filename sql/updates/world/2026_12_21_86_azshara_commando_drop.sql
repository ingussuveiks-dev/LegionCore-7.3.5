-- The original turn-in stone starts the Gob Squad scene after rewarding Commando Drop.
UPDATE creature_template SET AIName='SmartAI', gossip_menu_id=10853
WHERE entry=36918 AND AIName='' AND ScriptName='' AND gossip_menu_id=0;

UPDATE creature_template SET ScriptName='npc_azshara_commando_image'
WHERE entry=36924 AND AIName='' AND ScriptName='';

UPDATE creature_template SET faction=106
WHERE entry IN(36926,36927,36928,36929,36930) AND faction=35;

-- Grit already has the original Lob Fire and Flamethrower SmartAI rows.
UPDATE creature_template SET AIName='SmartAI'
WHERE entry=36930 AND AIName='' AND ScriptName='';

INSERT IGNORE INTO npc_text (ID,Probability0,BroadcastTextID0,VerifiedBuild)
VALUES (15064,1,36738,0),(15065,1,36740,0);

INSERT IGNORE INTO gossip_menu (MenuID,TextID) VALUES (10853,15064),(10853,15065);
INSERT IGNORE INTO gossip_menu_option (MenuID,OptionID,OptionNpc,OptionText,OptionBroadcastTextID,VerifiedBuild)
VALUES (10853,0,0,'',36739,0);

INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
     ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES
    (14,10853,15064,0,0,8,0,24434,0,0,0,0,'','Summoning Stone - rewarded header'),
    (14,10853,15065,0,0,8,0,24434,0,0,1,0,'','Summoning Stone - unrewarded header'),
    (15,10853,0,0,0,8,0,24434,0,0,0,0,'','Summoning Stone - shortcut requires the actual quest reward'),
    (15,10853,0,0,0,36,0,0,0,0,0,0,'','Summoning Stone - shortcut requires a living player'),
    (22,1,36918,0,0,8,0,24434,0,0,0,0,'','Summoning Stone - reward precedes the scene'),
    (22,1,36918,0,0,36,0,0,0,0,0,0,'','Summoning Stone - scene requires a living player'),
    (22,2,36918,0,0,8,0,24434,0,0,0,0,'','Summoning Stone - selected shortcut requires the actual quest reward'),
    (22,2,36918,0,0,36,0,0,0,0,0,0,'','Summoning Stone - selected shortcut requires a living player');

INSERT IGNORE INTO smart_scripts
    (entryorguid,source_type,id,link,event_type,event_chance,event_param1,event_param2,
     action_type,action_param1,action_param2,target_type,comment)
VALUES
    (36918,0,0,0,20,100,24434,0,11,69590,2,7,'Summoning Stone - On quest reward - Present the Gob Squad'),
    (36918,0,1,0,62,100,10853,0,11,69588,0,7,'Summoning Stone - On chosen shortcut - Teleport to Valormok');

INSERT IGNORE INTO creature_text
    (CreatureID,GroupID,ID,Text,Type,Language,Probability,BroadcastTextID,comment)
VALUES
    (36924,0,0,'',12,0,100,36741,'Image of Andorel - Assemble the squad'),
    (36924,1,0,'',12,0,100,36742,'Image of Andorel - Send the squad'),
    (36924,2,0,'',12,0,100,36743,'Image of Andorel - Explain the shortcut'),
    (36926,0,0,'',12,0,100,36758,'Ticker - Ready'),
    (36928,0,0,'',12,0,100,36756,'Patch - Form up'),
    (36930,0,0,'',12,0,100,36757,'Grit - Ready');

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName)
VALUES
    (69588,'spell_azshara_commando_return'),
    (69589,'spell_azshara_commando_summon'),
    (69594,'spell_azshara_commando_summon'),
    (69595,'spell_azshara_commando_summon'),
    (69596,'spell_azshara_commando_summon'),
    (69597,'spell_azshara_commando_summon'),
    (69598,'spell_azshara_commando_summon');

-- The native destination records are absent. Anchor the return by Andorel and the scene by the stone.
INSERT IGNORE INTO spell_target_position
    (id,target_map,target_position_x,target_position_y,target_position_z,target_orientation)
VALUES
    (69588,1,3008.0,-4138.5,101.56,0.65),
    (69589,1,2810.8,-3954.7,96.59,0.05),
    (69594,1,2809.6,-3957.6,96.59,0.35),
    (69595,1,2808.5,-3955.6,96.59,0.10),
    (69596,1,2808.6,-3953.5,96.59,6.1),
    (69597,1,2810.0,-3959.7,96.59,0.55),
    (69598,1,2809.8,-3951.4,96.59,5.9);
