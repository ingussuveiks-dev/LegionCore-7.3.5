-- The old optional Frostwall breadcrumb leads to Cordana, but she can start Safe Passage directly.
UPDATE quest_template SET MinLevel=94 WHERE ID=34216 AND MinLevel=90;
UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=34216 AND PrevQuestID=34209;
UPDATE quest_template_addon SET NextQuestID=0 WHERE ID=34209 AND NextQuestID=34216;
UPDATE creature_template SET ScriptName='npc_frostfire_safe_passage_cordana' WHERE entry=72814 AND ScriptName='' AND AIName='';

-- The patrol stops on the ridge, where the original 147219 summons Khadgar with properties 3488.
INSERT INTO spell_target_position (id,target_map,target_position_x,target_position_y,target_position_z,target_orientation) VALUES
(147219,1116,7695.24,5560.59,137.875,6.20);

INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,MinTimer,MaxTimer,SpellID,comment) VALUES
(72814,10,0,'',12,0,100,0,0,0,75151,0,0,0,'Safe Passage: Cordana begins escort'),
(72814,11,0,'',12,0,100,0,0,0,75152,0,0,0,'Safe Passage: Frostwind reconnaissance'),
(72814,12,0,'',12,0,100,0,0,0,75153,0,0,0,'Safe Passage: Shadow Council'),
(72814,13,0,'',12,0,100,0,0,0,75730,0,0,0,'Safe Passage: Cordana greets Khadgar'),
(72646,10,0,'',12,0,100,0,0,0,75732,0,0,0,'Safe Passage: Khadgar greets the player'),
(72646,11,0,'',12,0,100,0,0,0,75733,0,0,0,'Safe Passage: Khadgar senses the Shadow Council'),
(72646,12,0,'',12,0,100,0,0,0,76060,0,0,0,'Safe Passage: Khadgar requests an introduction'),
(72646,13,0,'',12,0,100,0,0,0,75731,0,0,0,'Safe Passage: Khadgar addresses Urquan'),
(72837,20,0,'',12,0,100,0,0,0,76061,0,0,0,'Safe Passage: Urquan welcomes the visitors');
