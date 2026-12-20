-- Move the player from the original low deck to Thrall's upper deck phase on acceptance.
UPDATE spell_area SET quest_end_status = 33
WHERE area = 4720 AND autocast = 1 AND aura_spell = 0 AND quest_end_status = 74
  AND ((spell = 67851 AND quest_start = 14014 AND quest_end = 14237)
    OR (spell = 67852 AND quest_start = 14237 AND quest_end = 14326)
    OR (spell = 67853 AND quest_start = 14241 AND quest_end = 14326));

-- The later phase 8 and upper-deck controller hand off to phase 05 when the town is complete.
UPDATE spell_area SET quest_end_status = 41
WHERE area = 4720 AND autocast = 1 AND aura_spell = 0 AND quest_end_status = 66 AND quest_end = 14245
  AND ((spell = 67853 AND quest_start = 14243) OR (spell = 68421 AND quest_start = 14326));

-- Keep Thrall's existing phase 2 approach available after Precious Cargo.
INSERT IGNORE INTO spell_area
    (spell, area, quest_start, quest_start_status, quest_end, quest_end_status, aura_spell, racemask, gender, autocast, classmask, active_event)
VALUES (67851, 4720, 14242, 64, 14326, 33, 0, 0, 2, 1, 0, 0);
