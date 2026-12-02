-- Restore the Frenzyheart camp receiver and the three Vekgar daily assignments.
START TRANSACTION;
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,spawntimesecs,curhealth) VALUES
(480398,28106,571,3711,4287,1,1,4869.281,5912.271,-40.38539,5.166174,120,1);

UPDATE creature_template SET gossip_menu_id=9745 WHERE entry=28106 AND gossip_menu_id=0;
INSERT INTO creature_template_addon (entry,bytes1,bytes2,auras) VALUES (28106,65536,1,'52215');
INSERT INTO spell_area (spell,area,quest_start,quest_end,aura_spell,racemask,classmask,active_event,gender,autocast,quest_start_status,quest_end_status) VALUES
(52217,4287,12692,0,0,0,0,0,2,1,64,11);

UPDATE quest_template_addon SET PrevQuestID=12692 WHERE ID IN(12703,12759,12760) AND PrevQuestID=12581;
INSERT INTO pool_template (entry,max_limit,description) VALUES (32700,1,'Vekgar - Frenzyheart combat daily');
INSERT INTO pool_quest (entry,pool_entry,description) VALUES
(12703,32700,'Kartak''s Rampage'),(12759,32700,'Tools of War'),(12760,32700,'Secret Strength of the Frenzyheart');

-- Optional supplies have quest-specific loot admission but do not replace the real kill objectives.
UPDATE quest_template SET ItemDrop1=39265,ItemDropQuantity1=1 WHERE ID=12703 AND ItemDrop1=0 AND ItemDropQuantity1=0;
UPDATE quest_template SET ItemDrop1=39696,ItemDropQuantity1=1 WHERE ID=12759 AND ItemDrop1=0 AND ItemDropQuantity1=0;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
    ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(19,0,12703,0,0,5,0,1104,240,0,0,0,'','Kartak requires current Frenzyheart friendship'),
(19,0,12759,0,0,5,0,1104,240,0,0,0,'','Tools of War requires current Frenzyheart friendship'),
(19,0,12760,0,0,5,0,1104,240,0,0,0,'','Secret Strength requires current Frenzyheart friendship'),
(1,28111,39265,0,0,9,0,12703,0,0,0,0,'','Oracle Blood comes from the actual Kartak assignment'),
(1,28112,39265,0,0,9,0,12703,0,0,0,0,'','Oracle Blood comes from the actual Kartak assignment'),
(4,25064,39695,0,0,9,0,12759,0,0,0,0,'','Spike Bomb comes from the actual Tools of War assignment'),
(4,25064,39696,0,0,9,0,12759,0,0,0,0,'','Volatile Trap comes from the actual Tools of War assignment'),
(4,25064,39697,0,0,9,0,12759,0,0,0,0,'','Ensnaring Trap comes from the actual Tools of War assignment');
-- Kartak shares the native vehicle and spell bar identified in the encounter data.
UPDATE creature_template SET VehicleId=257,spell1=52316,spell2=52271,spell3=52311,spell4=52272,spell5=52274,AIName='SmartAI'
WHERE entry=28116 AND VehicleId=0 AND AIName='' AND ScriptName='';

INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) VALUES
(28116,0,0,'You feel rage rise within you as your body binds with Kartak.',42,0,100,0,0,0,29005,'Kartak to the vehicle rider');

INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_chance,action_type,action_param1,target_type,comment) VALUES
(28116,0,0,1,54,100,8,0,1,'Kartak - On native summon - Passive'),
(28116,0,1,0,61,100,1,0,23,'Kartak - On native summon - Tell the summoner');

INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
    ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(17,0,52276,0,0,9,0,12703,0,0,0,0,'','The original blood ritual requires Kartak''s Rampage'),
(17,0,52276,0,0,23,0,4287,0,0,0,0,'','The original blood ritual happens in Kartak''s Hold'),
(17,0,52276,0,0,5,0,1104,240,0,0,0,'','The original blood ritual requires current Frenzyheart friendship');
COMMIT;
