-- The original summon controller remains available through the handoff.
-- INCOMPLETE/COMPLETE already excludes REWARDED for the same quest.
UPDATE `spell_area`
SET `quest_end` = 0, `quest_end_status` = 0
WHERE `spell` = 161109 AND `area` = 7042 AND `quest_start` IN (34434, 34740) AND `quest_start_status` = 10
  AND `quest_end` = `quest_start` AND `quest_end_status` = 64 AND `autocast` = 1
  AND `aura_spell` = 0 AND `racemask` = 0 AND `classmask` = 0 AND `active_event` = 0 AND `gender` = 2;
