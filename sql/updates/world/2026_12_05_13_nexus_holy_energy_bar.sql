-- The native Holy Energy bar and its existing threshold spells belong to incomplete quest 41629.
UPDATE `spell_area`
SET `quest_end_status` = 8
WHERE `spell` = 207066 AND `area` = 4120
  AND `quest_start` = 41629 AND `quest_start_status` = 8
  AND `quest_end` = 41629 AND `quest_end_status` = 66
  AND `aura_spell` = 0 AND `racemask` = 0 AND `classmask` = 16
  AND `active_event` = 0 AND `gender` = 2 AND `autocast` = 1;
