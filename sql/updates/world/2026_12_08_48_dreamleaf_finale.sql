-- Loot already gates both starters on the previous rank. Apply the same
-- prerequisite when an older character already carries the starter item.
UPDATE `quest_template_addon`
SET `PrevQuestID`=CASE `ID` WHEN 40020 THEN 40019 WHEN 40022 THEN 40021 END
WHERE `ID` IN (40020,40022) AND `PrevQuestID`=0;

-- Retain the original crystal, menu, offering and boss combat script. The
-- crystal AI now publishes one shared summon before taking the offering.
UPDATE `gameobject_template`
SET `AIName`='', `ScriptName`='go_turxoran_summoning_stone'
WHERE `entry`=244818 AND `type`=2 AND `Data3`=18844
  AND `AIName`='SmartGameObjectAI' AND `ScriptName`='';

DELETE FROM `smart_scripts`
WHERE (`entryorguid`=244818 AND `source_type`=1 AND `id`=0 AND
       `event_type`=62 AND `action_type`=80 AND `action_param1`=24481800)
   OR (`entryorguid`=24481800 AND `source_type`=9 AND
       ((`id`=0 AND `action_type`=57 AND `action_param1`=124102) OR
        (`id`=1 AND `action_type`=12 AND `action_param1`=98142)));

DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=244818
  AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=9
  AND `ConditionTarget`=0 AND `ConditionValue1`=40023 AND `NegativeCondition`=0;
