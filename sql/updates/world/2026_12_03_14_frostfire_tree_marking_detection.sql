-- Back to Work uses detection category 7 on the original Tree Marking objects.
-- INCOMPLETE (8) and COMPLETE (2) already exclude the REWARDED status (64).
UPDATE `spell_area`
SET `quest_end` = 0, `quest_end_status` = 0
WHERE `spell` = 49416 AND `area` = 6720
  AND `quest_start` = 34375 AND `quest_start_status` = 10
  AND `quest_end` = 34375 AND `quest_end_status` = 64
  AND `aura_spell` = 0 AND `racemask` = 0 AND `classmask` = 0
  AND `active_event` = 0 AND `gender` = 2 AND `autocast` = 1;
