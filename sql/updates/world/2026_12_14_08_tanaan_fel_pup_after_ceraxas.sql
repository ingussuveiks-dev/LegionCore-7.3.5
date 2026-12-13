-- The abandoned pup appears on the 26972 Temple of Sha'naar terrain near Ceraxas's original lair.
INSERT INTO creature_queststarter (id,quest) VALUES (90426,38428);
UPDATE creature_template SET AIName='SmartAI' WHERE entry=90434 AND AIName='' AND ScriptName='';
INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_chance,event_flags,action_type,action_param1,action_param2,action_param3,target_type,target_x,target_y,target_z,target_o,comment) VALUES
(-298752,0,0,0,6,100,1,12,90426,3,600000,8,3588.33,49.33,158.968,4.84,'Ceraxas - On death in the Temple of Sha’naar - Summon the Abandoned Fel Pup');
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(22,1,-298752,0,0,29,1,90426,70,0,1,0,'','Ceraxas - Keep a single live Abandoned Fel Pup after nearby respawns');
