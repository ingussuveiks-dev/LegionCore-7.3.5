UPDATE creature_template SET ScriptName='npc_kirthaven_hammelhand'
WHERE entry=48758 AND AIName='' AND ScriptName IN ('','npc_kirthaven_hammelhand');

UPDATE creature_template SET ScriptName='npc_kirthaven_caravan_lookout'
WHERE entry=48760 AND AIName='' AND ScriptName IN ('','npc_kirthaven_caravan_lookout');

UPDATE quest_template_addon SET PrevQuestID=28407 WHERE ID=28409 AND PrevQuestID=0;
UPDATE quest_template_addon SET PrevQuestID=28655 WHERE ID=28864 AND PrevQuestID=0;

INSERT IGNORE INTO gossip_menu (MenuID,TextID) VALUES (12459,68);

INSERT IGNORE INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ElseGroup,ConditionTypeOrReference,
 ConditionTarget,ConditionValue1,ConditionValue2,NegativeCondition,Comment) VALUES
(15,12459,0,0,9,0,28409,0,0,'Hammelhand - Something Brewed in progress'),
(15,12459,0,1,9,0,28864,0,0,'Hammelhand - Beer Run in progress');
