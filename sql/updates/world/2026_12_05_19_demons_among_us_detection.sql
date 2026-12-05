-- Jace's scene applies detection while Demons Among Us is incomplete.
UPDATE `spell_area`
SET `quest_end_status` = 8
WHERE `spell` = 100616 AND `area` = 1519 AND `quest_start` = 40593 AND `quest_end` = 40593
  AND `quest_start_status` = 8 AND `quest_end_status` = 66 AND `aura_spell` = 0
  AND `racemask` = 0 AND `classmask` = 0 AND `active_event` = 0 AND `gender` = 2 AND `autocast` = 0;
