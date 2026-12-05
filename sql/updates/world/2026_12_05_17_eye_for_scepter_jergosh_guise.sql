-- Guise of Jergosh belongs to the active Warlock scenario in Tol Barad.
UPDATE `spell_area`
SET `classmask` = 256, `quest_end_status` = 8
WHERE `spell` = 218545 AND `area` = 8309 AND `quest_start` = 43153 AND `quest_end` = 43153
  AND `quest_start_status` = 8 AND `quest_end_status` = 66 AND `aura_spell` = 0
  AND `racemask` = 0 AND `classmask` = 0 AND `active_event` = 0 AND `gender` = 2 AND `autocast` = 1;
