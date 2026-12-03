-- The original quest marker supplies x/y. The terrain below Yoon's raised house supplies z.
INSERT INTO `spell_target_position` (`id`, `target_map`, `target_position_x`, `target_position_y`, `target_position_z`, `target_orientation`)
VALUES (131461, 870, -160, 606, 168.06, 0)
ON DUPLICATE KEY UPDATE `target_map` = 870, `target_position_x` = -160, `target_position_y` = 606,
                        `target_position_z` = 168.06, `target_orientation` = 0;

-- The tutorial flower is guaranteed in the personal soil. Preserve the ordinary Dark Soil table.
UPDATE `gameobject_loot_template` SET `Chance` = 100
WHERE `Entry` = 210582 AND `Item` = 79269 AND `Currency` = 0 AND `Reference` = 0
  AND `QuestRequired` = 1 AND `LootMode` = 1 AND `MinCount` = 1 AND `MaxCount` = 1;

-- Native abandonment removes the collected quest-only flower.
UPDATE `quest_template` SET `ItemDrop1` = 79269, `ItemDropQuantity1` = 1
WHERE `ID` = 30257 AND `ItemDrop1` = 0 AND `ItemDropQuantity1` = 0;
