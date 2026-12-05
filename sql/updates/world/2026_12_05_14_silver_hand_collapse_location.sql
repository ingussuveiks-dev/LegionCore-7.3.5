-- The guarded collapse callback casts this teleport for an active Holy Paladin quest in map 1539.
UPDATE `spell_area`
SET `area` = -1539, `quest_start_status` = 10, `quest_end` = 0, `classmask` = 2, `autocast` = 0
WHERE `spell` = 211867 AND `area` = 5838
  AND `quest_start` = 42120 AND `quest_start_status` = 8
  AND `quest_end` = 42120 AND `quest_end_status` = 2
  AND `aura_spell` = 0 AND `racemask` = 0 AND `classmask` = 0
  AND `active_event` = 0 AND `gender` = 2 AND `autocast` = 1;
