START TRANSACTION;

-- Ga'nar signals this controller through SetData without an action invoker. Give
-- the controller the existing offer and encounter phases, and evaluate its
-- nearby-actor conditions from the controller itself.
UPDATE `creature` SET `phaseId` = '3374 3378'
WHERE `guid` = 385175 AND `id` = 231007 AND `map` = 1116 AND `phaseId` = '';

UPDATE `conditions` SET `ConditionTarget` = 1
WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 231007 AND `SourceId` = 0
  AND `SourceGroup` IN (1, 2) AND `ElseGroup` = 0 AND `ConditionTypeOrReference` = 29
  AND `ConditionTarget` = 0 AND `ConditionValue1` IN (70863, 74069) AND `ConditionValue2` = 100;

-- Lift Grulloc's player immunity between Ga'nar's confrontation spell and the
-- original attack signal. Keep his other flags and the existing reset row.
UPDATE `smart_scripts` SET `action_type` = 19, `action_param1` = 256
WHERE `entryorguid` = 7094100 AND `source_type` = 9 AND `id` = 4
  AND `action_type` = 18 AND `action_param1` = 0 AND `target_type` = 19 AND `target_param1` = 70863;

COMMIT;
