-- These original area auras only play scene packages. The start mask already
-- defines the exact quest state and excludes REWARDED for the same quest.
UPDATE `spell_area`
SET `quest_end` = 0, `quest_end_status` = 0
WHERE `autocast` = 1 AND `quest_end` = `quest_start` AND `quest_end_status` = 64
  AND `aura_spell` = 0 AND `racemask` = 0 AND `classmask` = 0 AND `gender` = 2 AND `active_event` = 0
  AND ((`spell` IN (159176, 159177) AND `area` = 7041 AND `quest_start` = 34420 AND `quest_start_status` = 2)
    OR (`spell` = 161119 AND `area` = 7042 AND `quest_start` IN (34436, 34741) AND `quest_start_status` = 8));
