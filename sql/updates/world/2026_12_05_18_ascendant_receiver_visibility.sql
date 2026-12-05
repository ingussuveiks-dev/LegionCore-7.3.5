-- Genn uses a type-30 invisibility aura until the two Vault of Eyir quests are done.
UPDATE `spell_area`
SET `quest_end` = 39122, `quest_end_status` = 11
WHERE `spell` = 100044 AND `area` = 7736 AND `quest_start` = 39092 AND `quest_end` = 39092
  AND `quest_start_status` = 74 AND `quest_end_status` = 0 AND `aura_spell` = 0
  AND `racemask` = 0 AND `classmask` = 0 AND `active_event` = 0 AND `gender` = 2 AND `autocast` = 1;
