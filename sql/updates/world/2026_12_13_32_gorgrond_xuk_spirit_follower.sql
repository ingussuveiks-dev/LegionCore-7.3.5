-- Use the authored questgiver in the existing Zero Xuks Given completion phase.
-- Preserve the existing Legion placement and avoid displaying both spirit versions.
UPDATE creature SET id=85980
WHERE guid=343654 AND id=86156 AND map=1116 AND zoneId=6721 AND PhaseId='3870';
