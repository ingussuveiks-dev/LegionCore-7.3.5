-- Muyoh needs both prerequisite reports. Each creature can be observed once per spawn.
START TRANSACTION;

SET @sowing_original := (
    (SELECT COUNT(*) FROM `creature_template` WHERE `entry` IN (37090, 37091) AND `AIName`='SmartAI' AND `ScriptName`='')=2
    AND NOT EXISTS (SELECT 1 FROM `spell_script_names` WHERE `spell_id` IN (-70458, 70458))
    AND NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry`=24566)
    AND (SELECT COUNT(*) FROM `creature_queststarter` WHERE `id`=38314 AND `quest` IN (24566, 24570, 24571))=3
    AND (SELECT COUNT(*) FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (37090, 37091)
        AND `id`=0 AND `link`=1 AND `event_type`=8 AND `event_param1`=70458 AND `action_type`=87
        AND `action_param1`=3709000 AND `action_param2`=3709001 AND `action_param3`=3709002 AND `target_type`=1)=2
    AND EXISTS (SELECT 1 FROM `smart_scripts` WHERE `source_type`=9 AND `entryorguid`=3709002
        AND `id`=0 AND `action_type`=11 AND `action_param1`=71428)
);

UPDATE `creature_template` SET `ScriptName`='npc_barrens_soothing_seeds'
WHERE @sowing_original AND `entry` IN (37090, 37091);

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT 70458, 'spell_barrens_soothing_seeds' WHERE @sowing_original;

UPDATE `smart_scripts` SET `event_flags`=`event_flags`|1
WHERE @sowing_original AND `source_type`=0 AND `entryorguid` IN (37090, 37091) AND `id`=0;

INSERT INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
 `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`)
SELECT 19, 0, 24566, 0, 0, 8, 0, 24570, 0, 0, 0, 'Sowing a Solution requires rewarded Adder Subtraction' WHERE @sowing_original
UNION ALL
SELECT 19, 0, 24566, 0, 0, 8, 0, 24571, 0, 0, 0, 'Sowing a Solution requires rewarded Lashvine Seeds' WHERE @sowing_original;

COMMIT;
