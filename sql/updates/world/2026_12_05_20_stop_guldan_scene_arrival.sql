-- Maiev's native quest-start script plays the Betrayer chamber scene.
UPDATE `spell_area`
SET `classmask` = 2048, `quest_end_status` = 8
WHERE `spell` = 187864 AND `area` = 7814 AND `quest_start` = 38723 AND `quest_end` = 38723
  AND `quest_start_status` = 10 AND `quest_end_status` = 64 AND `aura_spell` = 0
  AND `racemask` = 0 AND `classmask` = 0 AND `active_event` = 0 AND `gender` = 2 AND `autocast` = 0;
