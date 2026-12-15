-- Match Graddoc's native SmartAI travel gate at the spell-click entry point as well.
INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
     `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
SELECT 18, 103863, 46598, 0, 0, 9, 0, 39771, 0, 0, 0, 0, '', 'Graddoc - boarding requires The Voice of Thunder in progress'
WHERE EXISTS (SELECT 1 FROM `npc_spellclick_spells` WHERE `npc_entry` = 103863 AND `spell_id` = 46598)
  AND EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceGroup` = 1 AND `SourceEntry` = 103863
    AND `SourceId` = 0 AND `ElseGroup` = 0 AND `ConditionTypeOrReference` = 9 AND `ConditionTarget` = 0
    AND `ConditionValue1` = 39771 AND `ConditionValue2` = 0 AND `ConditionValue3` = 0 AND `NegativeCondition` = 0)
  AND NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 103863 AND `SourceEntry` = 46598
    AND `SourceId` = 0 AND `ElseGroup` = 0 AND `ConditionTypeOrReference` = 9 AND `ConditionTarget` = 0
    AND `ConditionValue1` = 39771 AND `ConditionValue2` = 0 AND `ConditionValue3` = 0 AND `NegativeCondition` = 0);
