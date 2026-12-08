START TRANSACTION;

-- The quest loader expects the unsigned all-races sentinel for unrestricted tracking quests.
UPDATE quest_template
SET AllowableRaces = 18446744073709551615
WHERE ID IN (48381, 60093, 60094, 60095) AND AllowableRaces = 0;

COMMIT;
