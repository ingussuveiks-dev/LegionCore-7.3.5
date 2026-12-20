-- SpellArea's quest_end_status admits these states until the handoff is rewarded.
-- Keep the existing quest giver visible on the completed turn-in as well as during the quest.
UPDATE spell_area SET quest_end_status = 43
WHERE area = 4720 AND quest_end_status = 64 AND autocast = 1 AND aura_spell = 0
  AND ((spell = 68750 AND quest_start = 14245 AND quest_start_status = 66 AND quest_end = 24868)
    OR (spell = 72157 AND quest_start = 24868 AND quest_start_status = 64 AND quest_end = 24929));
