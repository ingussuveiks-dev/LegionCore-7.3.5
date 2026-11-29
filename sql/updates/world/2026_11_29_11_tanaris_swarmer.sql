-- Just Trying to Kill Some Bugs: keep event 23829 and its four visuals,
-- and let the spell and the active Swarmer seat resolve the sole recipient.
START TRANSACTION;

SET @swarmer_scope := (
    EXISTS (SELECT 1 FROM `quest_objectives` WHERE `ID`=266437 AND `QuestID`=24953 AND `Type`=0 AND `ObjectID`=38996 AND `Amount`=1)
    AND (SELECT COUNT(*) FROM `event_scripts` WHERE `id`=23829)=4
    AND (SELECT COUNT(*) FROM `event_scripts` WHERE `id`=23829 AND `command`=10 AND `datalong`=37522 AND `datalong2`=5000)=4
    AND EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=38748 AND `VehicleId`=654 AND `AIName`='' AND `ScriptName`='')
    AND EXISTS (SELECT 1 FROM `smart_scripts` WHERE `entryorguid`=37522 AND `source_type`=0 AND `id`=0 AND `link`=1 AND `event_type`=54 AND `action_type`=11 AND `action_param1`=89826)
    AND EXISTS (SELECT 1 FROM `smart_scripts` WHERE `entryorguid`=37522 AND `source_type`=0 AND `id`=1 AND `link`=2 AND `action_type`=33 AND `action_param1`=38996 AND `target_type`=18)
    AND EXISTS (SELECT 1 FROM `smart_scripts` WHERE `entryorguid`=37522 AND `source_type`=0 AND `id`=2 AND `link`=3 AND `action_type`=80 AND `action_param1`=3752200)
    AND EXISTS (SELECT 1 FROM `smart_scripts` WHERE `entryorguid`=37522 AND `source_type`=0 AND `id`=3 AND `action_type`=28 AND `action_param1`=72976 AND `target_type`=18)
    AND EXISTS (SELECT 1 FROM `smart_scripts` WHERE `entryorguid`=3752200 AND `source_type`=9 AND `id`=0 AND `action_type`=62 AND `action_param1`=1 AND `target_type`=18)
    AND NOT EXISTS (SELECT 1 FROM `spell_script_names` WHERE `spell_id`=73211)
);

UPDATE `creature_template` SET `ScriptName`='npc_tanaris_mind_controlled_swarmer'
WHERE @swarmer_scope AND `entry`=38748;

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT 73211, 'spell_tanaris_detonate_silithid' WHERE @swarmer_scope;

UPDATE `smart_scripts` SET `link`=0 WHERE @swarmer_scope AND `entryorguid`=37522 AND `source_type`=0 AND `id`=0;
DELETE FROM `smart_scripts` WHERE @swarmer_scope AND (
    (`entryorguid`=37522 AND `source_type`=0 AND `id` IN (1,2,3))
    OR (`entryorguid`=3752200 AND `source_type`=9 AND `id`=0)
);

COMMIT;
