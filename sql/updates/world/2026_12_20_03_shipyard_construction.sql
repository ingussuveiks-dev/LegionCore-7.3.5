-- All Hands on Deck. The matching server saves the exterior plot with the paid quest reward.
UPDATE `quest_template` SET `RewardDisplaySpell1` = 185915, `RewardSpell` = 185915 WHERE `ID` = 38259;
UPDATE `quest_template` SET `RewardDisplaySpell1` = 186007, `RewardSpell` = 186007 WHERE `ID` = 38574;

-- DB2 effect 0 uses TARGET_DEST_DB. These land on the extracted faction docks.
INSERT IGNORE INTO `spell_target_position`
(`ID`, `target_map`, `target_position_x`, `target_position_y`, `target_position_z`, `target_orientation`) VALUES
(185915, 1473, 2168, 380, 6.05, 1.57),
(186007, 1474, 5394, 4996, 5.65, 0.55);
