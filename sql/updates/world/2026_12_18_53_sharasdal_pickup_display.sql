-- Use the 26972 Sharas'dal world model and keep the nearby credit marker invisible.
START TRANSACTION;

UPDATE gameobject_template
SET displayId = 37929, size = 1
WHERE entry = 249342 AND type = 3 AND displayId = 9806 AND size = 2 AND ScriptName = 'go_art_sharasdal';

UPDATE creature
SET modelid = 21072
WHERE guid = 362096 AND id = 105787 AND map = 1600 AND PhaseId = '7002' AND modelid IN (0, 328);

COMMIT;
