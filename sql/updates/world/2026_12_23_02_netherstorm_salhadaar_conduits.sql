-- Replace the working timer-only encounter with the three real conduit receipts.
START TRANSACTION;

SET @salhadaar_restore := (
    (SELECT COUNT(*) FROM `creature_template` WHERE `entry`=20454
        AND `AIName`='SmartAI' AND `ScriptName`='' AND `faction`=35)=1
    AND (SELECT COUNT(*) FROM `gameobject_template` WHERE `entry`=184561
        AND `type`=10 AND `AIName`='SmartGameObjectAI' AND `ScriptName`='')=1
    AND (SELECT COUNT(*) FROM `creature` WHERE `map`=530 AND
        ((`id`=20454 AND `guid`=26090) OR (`id`=20769 AND `guid` IN (260451,260452,260453))))=4
    AND (SELECT COUNT(*)=6 AND SUM(
        (`source_type`=0 AND `entryorguid`=20454 AND `link`=0 AND
            ((`id`=0 AND `event_type`=1 AND `action_type`=80 AND `action_param1`=2045400)
             OR (`id`=1 AND `event_type`=11 AND `action_type`=2 AND `action_param1`=35)))
        OR (`source_type`=1 AND `entryorguid`=184561 AND `id`=0 AND `link`=0
            AND `event_type`=60 AND `action_type`=45 AND `action_param1`=0
            AND `action_param2`=1 AND `target_param1`=20769)
        OR (`source_type`=9 AND `entryorguid`=2045400 AND
            ((`id`=0 AND `action_type`=1 AND `action_param1`=0)
             OR (`id`=1 AND `action_type`=2 AND `action_param1`=14)
             OR (`id`=2 AND `action_type`=49 AND `target_type`=18))))=6
        FROM `smart_scripts` WHERE (`source_type`=0 AND `entryorguid` IN (20454,-26090))
            OR (`source_type`=1 AND `entryorguid`=184561) OR (`source_type`=9 AND `entryorguid`=2045400))
    AND NOT EXISTS (SELECT 1 FROM `spell_script_names` WHERE `spell_id`=35683)
);

UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_nexus_king_salhadaar'
WHERE @salhadaar_restore=1 AND `entry`=20454;

UPDATE `gameobject_template` SET `AIName`='', `ScriptName`='go_protectorate_disruptor'
WHERE @salhadaar_restore=1 AND `entry`=184561;

INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`)
SELECT 35683,'spell_protectorate_disruptor' WHERE @salhadaar_restore=1;

DELETE FROM `smart_scripts`
WHERE @salhadaar_restore=1 AND ((`entryorguid`=20454 AND `source_type`=0)
    OR (`entryorguid`=184561 AND `source_type`=1));

-- Remove only the original timed-list actions and the original aura-poll condition.
DELETE FROM `smart_scripts`
WHERE @salhadaar_restore=1 AND `entryorguid`=2045400 AND `source_type`=9 AND
    ((`id`=0 AND `action_type`=1 AND `action_param1`=0)
     OR (`id`=1 AND `action_type`=2 AND `action_param1`=14)
     OR (`id`=2 AND `action_type`=49 AND `target_type`=18));
DELETE FROM `conditions`
WHERE @salhadaar_restore=1 AND `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1
    AND `SourceEntry`=20454 AND `SourceId`=0 AND `ElseGroup`=0
    AND `ConditionTypeOrReference`=1 AND `ConditionTarget`=1 AND `ConditionValue1`=45537
    AND `ConditionValue2`=0 AND `ConditionValue3`=0 AND `NegativeCondition`=1;

SET @salhadaar_restore := NULL;
COMMIT;
