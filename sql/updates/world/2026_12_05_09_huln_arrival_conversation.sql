-- The original arrival conversation belongs to the active quest in the flashback area.
UPDATE spell_area
SET quest_end=0
WHERE spell=201964 AND area=7838 AND quest_start=39983 AND quest_start_status=8
    AND quest_end=39983 AND quest_end_status=67 AND autocast=1;
