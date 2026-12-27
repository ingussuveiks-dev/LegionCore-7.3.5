-- Wanted: Dead! belongs to the active Stormwind attempt.
UPDATE spell_area
SET quest_end_status=8
WHERE spell=221385 AND area=1519 AND quest_start=37448 AND quest_end=37689
    AND aura_spell=0 AND racemask=0 AND classmask=8 AND active_event=0 AND gender=2
    AND autocast=1 AND quest_start_status=64 AND quest_end_status=64;
