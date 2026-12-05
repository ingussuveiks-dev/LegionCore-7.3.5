-- The original toast override is available during the incomplete quest in the Chamber of Shadows.
UPDATE spell_area
SET quest_end=0
WHERE spell=210531 AND area=8012 AND quest_start=40950 AND quest_start_status=8
    AND quest_end=40950 AND quest_end_status=66 AND classmask=8 AND autocast=1;
