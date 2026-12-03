-- Tar'Thog uses the bridge scene. The neighboring training grounds use the native summon aura.
UPDATE `spell_area`
SET `quest_end` = 0, `quest_end_status` = 0
WHERE `spell` = 163023 AND `area` = 7129 AND `autocast` = 1 AND `quest_start` = 34425
  AND `quest_start_status` = 10 AND `quest_end` = 34425 AND `quest_end_status` = 64;

UPDATE `spell_area`
SET `spell` = 161899, `quest_start_status` = 8, `quest_end` = 0, `quest_end_status` = 0
WHERE `spell` = 163023 AND `area` = 7040 AND `autocast` = 1 AND `quest_start` = 34425
  AND `quest_start_status` = 10 AND `quest_end` = 34425 AND `quest_end_status` = 64;
