START TRANSACTION;

-- Consume this spell-click when the release list starts, before another
-- player can redirect its deferred credit. Respawn restores the NPC flag.
INSERT INTO `smart_scripts`
(`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`,
 `action_type`, `action_param1`, `target_type`, `comment`)
VALUES (120156, 0, 3, 0, 61, 100, 83, 16777216, 1,
        'Corrupted Rooksguard - On release - Close the spell-click until respawn')
ON DUPLICATE KEY UPDATE `id`=`smart_scripts`.`id`;

UPDATE `smart_scripts`
SET `event_flags`=`event_flags` | 1
WHERE `entryorguid`=120156 AND `source_type`=0 AND `id`=0
  AND `link`=3 AND `event_type`=8 AND `event_param1`=239447
  AND `action_type`=80 AND `action_param1`=12015600 AND `target_type`=1;

INSERT INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
 `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `Comment`)
VALUES (18, 120156, 239447, 0, 0, 9, 0, 46107, 'Corrupted Rooksguard - Release click requires Source of the Corruption'),
       (22, 1, 120156, 0, 0, 9, 0, 46107, 'Corrupted Rooksguard - Release spell requires Source of the Corruption')
ON DUPLICATE KEY UPDATE `Comment`=`conditions`.`Comment`;

COMMIT;
