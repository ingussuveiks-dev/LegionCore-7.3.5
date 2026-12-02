-- Restore the Heroic execution encounter and its native Unused Axe loot.
START TRANSACTION;
INSERT INTO areatrigger_scripts (entry,ScriptName) VALUES (4524,'at_shattered_execution');

UPDATE creature_template SET ScriptName='npc_shattered_executioner' WHERE entry=17301 AND ScriptName='' AND AIName='';

UPDATE creature_loot_template SET Chance=100
WHERE Entry=17301 AND Item=31716 AND QuestRequired=1 AND LootMode=2;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
    ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(1,17301,31716,0,0,22,0,540,0,0,0,0,'condition_shattered_unused_axe','Unused Axe from the active Heroic execution before the last prisoner dies');

INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) VALUES
(16808,3,0,'The Alliance dares to intrude this far into my fortress? Bring out the Honor Hold prisoners and call for the executioner! They''ll pay with their lives for this trespass!',14,0,100,0,0,0,13721,'Kargath calls for the execution of the Alliance prisoners'),
(16808,4,0,'Thrall''s false Horde dares to intrude this far into my fortress? Bring out the Thrallmar prisoners and call for the executioner! They''ll pay with their lives for this trespass!',14,0,100,0,0,0,13722,'Kargath calls for the execution of the Horde prisoners');
COMMIT;
