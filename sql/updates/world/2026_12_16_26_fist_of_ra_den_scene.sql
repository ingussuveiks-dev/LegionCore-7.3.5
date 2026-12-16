-- The spellclick target supplies the pedestal landing for the native jump and scene 1163.
INSERT INTO `spell_target_position` (`id`, `target_map`, `target_position_x`, `target_position_y`,
    `target_position_z`, `target_orientation`)
SELECT 199859, `map`, `position_x`, `position_y`, `position_z`, `orientation`
FROM `creature`
WHERE `guid` = 371122 AND `id` = 101415 AND `map` = 1526
  AND NOT EXISTS (SELECT 1 FROM `spell_target_position` WHERE `id` = 199859);
