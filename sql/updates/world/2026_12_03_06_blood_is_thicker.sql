START TRANSACTION;

-- Spawn Blood Pool creates fishing hole 194479, whose actual treasure key is 27003.
INSERT IGNORE INTO `gameobject_loot_template`
    (`Entry`, `Item`, `Currency`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`)
VALUES (27003, 45905, 0, 0, 100, 1, 1, 0, 1, 1, 'Pool of Blood - Blood Is Thicker');

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`)
VALUES (63471, 'spell_spawn_blood_pool');

-- Resolve a pet or guardian's final blow to its player, keeping the real death event.
UPDATE `smart_scripts`
SET `target_type` = 130, `target_param1` = 100
WHERE `entryorguid` IN (24613, 24614, 25482, 25488, 25743)
  AND `source_type` = 0 AND `event_type` = 6 AND `action_type` = 11 AND `action_param1` = 46221
  AND `target_type` = 7 AND `target_param1` = 0;

COMMIT;
