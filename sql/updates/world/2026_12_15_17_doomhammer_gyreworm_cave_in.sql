-- The rocks and the Gyreworm share the instance's base phase.
UPDATE `gameobject`
SET `PhaseId` = ''
WHERE `guid` = 136982 AND `id` = 244942 AND `map` = 1503 AND `PhaseId` = '5325';

-- The native opening animation leaves the passage clear for the rest of the instance.
UPDATE `gameobject_template`
SET `Data2` = 0
WHERE `entry` = 244942 AND `type` = 0 AND `displayId` = 10265 AND `Data2` = 3000
  AND EXISTS (SELECT 1 FROM `gameobject` WHERE `guid` = 136982 AND `id` = 244942 AND `map` = 1503);
