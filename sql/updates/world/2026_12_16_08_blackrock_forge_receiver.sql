-- The phased high-ground Drek'Thar already offers and ends the Forge quests.
-- Remove the unphased duplicate at the same spot only when the original still exists.
CREATE TEMPORARY TABLE blackrock_forge_original AS
SELECT guid FROM creature
WHERE guid = 259221 AND id = 78996 AND map = 1265 AND zoneId = 7025 AND areaId = 7043 AND PhaseId = '3394'
    AND ABS(position_x - 4418.0) < 0.1 AND ABS(position_y + 2090.69) < 0.1;

DELETE duplicate FROM creature AS duplicate
JOIN blackrock_forge_original AS original ON original.guid = 259221
WHERE duplicate.guid = 260549 AND duplicate.id = 78996 AND duplicate.map = 1265
    AND duplicate.zoneId = 7025 AND duplicate.areaId = 7043 AND duplicate.PhaseId = ''
    AND ABS(duplicate.position_x - 4417.39) < 0.1 AND ABS(duplicate.position_y + 2090.37) < 0.1;

DROP TEMPORARY TABLE blackrock_forge_original;
