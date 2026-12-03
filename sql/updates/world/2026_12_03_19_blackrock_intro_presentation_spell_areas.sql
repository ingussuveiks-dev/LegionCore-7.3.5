-- Retain the original quest start status for the Blackrock Forge and
-- gunpowder scenes, the Iron Bastion scene, and its escape movement aura.
UPDATE `spell_area`
SET `quest_end` = 0, `quest_end_status` = 0
WHERE `autocast` = 1 AND `quest_end` = `quest_start`
  AND `aura_spell` = 0 AND `racemask` = 0 AND `classmask` = 0 AND `gender` = 2 AND `active_event` = 0
  AND ((`spell` = 163263 AND `area` = 7043 AND `quest_start` = 34439 AND `quest_start_status` = 10 AND `quest_end_status` = 64)
    OR (`spell` = 162676 AND `area` = 7043 AND `quest_start` = 34987 AND `quest_start_status` = 2 AND `quest_end_status` = 64)
    OR (`spell` IN (163618, 178256) AND `area` = 7025 AND `quest_start` IN (34446, 35884)
        AND `quest_start_status` = 8 AND `quest_end_status` = 66));
