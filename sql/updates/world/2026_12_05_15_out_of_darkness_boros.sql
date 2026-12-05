-- Enable Maintain Boros only for the active Priest quest at Darkstone Isle.
UPDATE `spell_area`
SET `quest_end_status` = 8
WHERE `spell` = 210010 AND `area` = 8143 AND `quest_start` = 41967 AND `quest_end` = 41967
  AND `quest_start_status` = 8 AND `quest_end_status` = 66 AND `aura_spell` = 0
  AND `racemask` = 0 AND `classmask` = 16 AND `active_event` = 0 AND `gender` = 2 AND `autocast` = 1;

-- The summon path now rejects duplicates for its actual owner before publication.
DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId` = 17 AND `SourceGroup` = 0 AND `SourceEntry` = 210010 AND `SourceId` = 0
  AND `ElseGroup` = 0 AND `ConditionTypeOrReference` = 29 AND `ConditionTarget` = 0
  AND `ConditionValue1` = 105875 AND `ConditionValue2` = 80 AND `ConditionValue3` = 0 AND `NegativeCondition` = 1
  AND `ScriptName` = '';

-- Use Boros's existing greeting group, leaving the linked attack intact.
UPDATE `smart_scripts`
SET `action_param1` = 0
WHERE `entryorguid` = 105875 AND `source_type` = 0 AND `id` = 0 AND `link` = 1 AND `event_type` = 54
  AND `action_type` = 1 AND `action_param1` = 209342 AND `target_type` = 1
  AND EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID` = 105875 AND `GroupID` = 0 AND `BroadcastTextId` = 108775);
