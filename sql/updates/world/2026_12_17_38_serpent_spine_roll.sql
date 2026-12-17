-- Restore the Serpent's Spine vehicle and its quest-specific starting option.
INSERT IGNORE INTO npc_text (ID,Probability0,BroadcastTextID0,VerifiedBuild) VALUES (54049,1,0,26972);
INSERT IGNORE INTO gossip_menu (MenuID,TextID) VALUES (54049,54049);
INSERT IGNORE INTO gossip_menu_option (MenuID,OptionID,OptionNpc,OptionText,ActionMenuID,VerifiedBuild)
VALUES (54049,0,1,'Let''s roll.',0,26972);
UPDATE creature_template SET ScriptName='npc_serpent_spine_kelari'
WHERE entry=58704 AND ScriptName IN('','npc_serpent_spine_kelari') AND AIName='';
UPDATE creature_template SET ScriptName='npc_serpent_spine_roller'
WHERE entry=65315 AND VehicleId=2411 AND ScriptName IN('','npc_serpent_spine_roller') AND AIName='';

-- Preserve normal oil behavior outside this personal race.
INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES (125418,'spell_serpent_spine_oil');
