-- Preserve the Legion node types, locks and loot keys. Restore quest rows
-- at the actual keys consulted by the gathering-node loot dispatcher.
INSERT INTO `gameobject_loot_template`
    (`Entry`, `Item`, `Reference`, `Currency`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`)
VALUES
    (40747, 76973, 0, 0, 100, 1, 1, 0, 1, 1), -- Dreamleaf
    (41153, 78918, 0, 0, 100, 1, 1, 0, 1, 1), -- Shared Imperial Lotus
    (41463, 80231, 0, 0, 100, 1, 1, 0, 1, 1), -- Goldenfire Orchid
    (41640, 81250, 0, 0, 100, 1, 1, 0, 1, 1), -- Both Snarlvine models
    (42013, 82298, 0, 0, 100, 1, 1, 0, 4, 7), -- Volatile Blooms, Legion count
    (212902, 84779, 0, 0, 100, 1, 1, 0, 1, 1) -- Solidified Amber
ON DUPLICATE KEY UPDATE `Entry` = `Entry`;

-- The original prompts are BroadcastText IDs. Data14 is the post-loot spell
-- slot for type 50 (42231 has no spell; 24982 would remove Trick or Treat).
UPDATE `gameobject_template` SET `Data9` = 42231, `Data14` = 0
WHERE `entry` = 210209 AND `type` = 50 AND `Data9` = 0 AND `Data14` = 42231;
UPDATE `gameobject_template` SET `Data9` = 24982, `Data14` = 0
WHERE `entry` IN (211025, 211684, 212902) AND `type` = 50 AND `Data9` = 0 AND `Data14` = 24982;

-- Item drop slots remove earned quest-only goods on abandonment. The Imperial
-- Lotus is a shared objective, so neither quest removes the other quest's supply.
UPDATE `quest_template` SET `ItemDrop1` = 76973, `ItemDropQuantity1` = 1 WHERE `ID` = 29581 AND `ItemDrop1` = 0;
UPDATE `quest_template` SET `ItemDrop1` = 80231, `ItemDropQuantity1` = 1 WHERE `ID` = 30479 AND `ItemDrop1` = 0;
UPDATE `quest_template` SET `ItemDrop1` = 81250, `ItemDropQuantity1` = 10 WHERE `ID` = 30790 AND `ItemDrop1` = 0;
UPDATE `quest_template` SET `ItemDrop1` = 82298, `ItemDropQuantity1` = 0 WHERE `ID` = 30943 AND `ItemDrop1` = 0;
UPDATE `quest_template` SET `ItemDrop1` = 84779, `ItemDropQuantity1` = 1 WHERE `ID` = 31086 AND `ItemDrop1` = 0;
