-- Skullcrusher at the Hammer of Twilight. The native intro and both faction parties now own their actors.
UPDATE creature_template SET ScriptName='npc_skullcrusher_hammer', npcflag=npcflag|1
WHERE entry=46717 AND AIName='' AND ScriptName IN('','npc_skullcrusher_hammer');

UPDATE creature_template SET ScriptName='npc_skullcrusher_intro_camera'
WHERE entry=46904 AND AIName='' AND ScriptName IN('','npc_skullcrusher_intro_camera');

UPDATE creature_template SET ScriptName='npc_skullcrusher_intro_gronn'
WHERE entry=46899 AND AIName='' AND ScriptName IN('','npc_skullcrusher_intro_gronn');

UPDATE creature_template SET ScriptName='npc_skullcrusher_battle'
WHERE entry=46732 AND AIName='' AND ScriptName IN('','npc_skullcrusher_battle');

UPDATE creature_template SET ScriptName='npc_skullcrusher_leader'
WHERE entry IN(46895,46897) AND AIName='' AND ScriptName IN('','npc_skullcrusher_leader');

UPDATE creature_template SET ScriptName='npc_skullcrusher_instrument'
WHERE entry IN(50653,50655) AND AIName='' AND ScriptName IN('','npc_skullcrusher_instrument');

INSERT IGNORE INTO creature_questender (id,quest)
VALUES (46895,27787),(46897,27788);

-- The permanent placeholders below overlap the exact private battle. Keep unrelated summit spawns.
DELETE FROM creature
WHERE map=0 AND (guid,id) IN
((192104,46893),(192105,47039),(192106,46897),(192108,46732),
 (192234,50640),(192235,50636),(192236,50635),(192237,50638),(192238,50643),(192240,50655),
 (192241,50599),(192242,50600),(192243,50599),(192244,50600),(192245,50599),(192246,50600),
 (192247,50599),(192248,50600),(192249,50599),(192250,50600),(192251,50599),(192252,50600))
AND position_x BETWEEN -5280 AND -5210 AND position_y BETWEEN -4870 AND -4780 AND position_z BETWEEN 444 AND 462;