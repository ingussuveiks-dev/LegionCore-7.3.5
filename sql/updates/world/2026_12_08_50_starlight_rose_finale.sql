-- Match the existing item drop gate when the spade handle is already owned.
UPDATE `quest_template_addon`
SET `PrevQuestID`=40035
WHERE `ID`=40036 AND `PrevQuestID`=0;

-- Only the summoned Tharillon drops the quest notes. Enable them in his
-- normal loot mode and keep them tied to the active quest.
UPDATE `creature_loot_template`
SET `LootMode`=1, `QuestRequired`=1
WHERE `Entry`=98214 AND `Item`=129209 AND `Currency`=0 AND `Reference`=0
  AND `LootMode`=0 AND `QuestRequired`=0;

-- Retain the offered choice and combat scripts. The new offering handler
-- charges the twenty carried dust only after the actual fight is published.
UPDATE `gameobject_template`
SET `AIName`='', `ScriptName`='go_tharillon_pile_of_herbs'
WHERE `entry`=244850 AND `type`=2 AND `Data3`=18858
  AND `AIName`='SmartGameObjectAI' AND `ScriptName`='';

DELETE FROM `smart_scripts`
WHERE `entryorguid`=244850 AND `source_type`=1 AND `event_type`=62
  AND `event_param1`=18858 AND `event_param2`=1 AND
    ((`id`=0 AND `action_type`=12 AND `action_param1`=98214) OR
     (`id`=1 AND `action_type`=57 AND `action_param1`=129158 AND `action_param2`=20));

DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=244850
  AND `SourceId`=1 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=29
  AND `ConditionTarget`=0 AND `ConditionValue1`=98214 AND `ConditionValue2`=40 AND `NegativeCondition`=1;
