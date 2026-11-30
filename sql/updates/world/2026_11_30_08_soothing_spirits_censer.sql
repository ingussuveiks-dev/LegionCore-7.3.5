-- The summoned incense belongs to the player who used the Holy Censer.
START TRANSACTION;

SET @soothing_original := (
    EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=43925 AND `AIName`='SmartAI' AND `ScriptName`='')
    AND NOT EXISTS (SELECT 1 FROM `spell_script_names` WHERE `spell_id` IN (-82194, 82194))
    AND (SELECT COUNT(*) FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (43923, 43925))=5
    AND (SELECT COUNT(*) FROM `smart_scripts` WHERE `source_type`=0 AND (
        (`entryorguid`=43923 AND `id`=0 AND `link`=1 AND `event_type`=38 AND `event_param1`=1 AND `event_param2`=1
            AND `action_type`=33 AND `action_param1`=43930 AND `target_type`=21 AND `target_param1`=10)
        OR (`entryorguid`=43923 AND `id`=1 AND `link`=2 AND `event_type`=61 AND `action_type`=37 AND `target_type`=1)
        OR (`entryorguid`=43923 AND `id`=2 AND `link`=0 AND `event_type`=61 AND `action_type`=45 AND `action_param1`=1000 AND `target_type`=1)
        OR (`entryorguid`=43925 AND `id`=0 AND `link`=1 AND `event_type`=54 AND `action_type`=11 AND `action_param1`=82199 AND `target_type`=1)
        OR (`entryorguid`=43925 AND `id`=1 AND `link`=0 AND `event_type`=61 AND `action_type`=45 AND `action_param1`=1 AND `action_param2`=1
            AND `target_type`=19 AND `target_param1`=43923 AND `target_param2`=10)
    ))=5
);

UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_duskwood_incense_cloud'
WHERE @soothing_original AND `entry`=43925;

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT 82194, 'spell_duskwood_holy_censer' WHERE @soothing_original;

DELETE FROM `smart_scripts` WHERE @soothing_original AND `source_type`=0 AND `entryorguid` IN (43923, 43925);

COMMIT;
