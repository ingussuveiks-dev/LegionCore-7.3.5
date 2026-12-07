-- Quest POI 278531 identifies Prince's Plunder as the source for 112018.
-- Preserve the original goober model, lock, caption and spawn data.
UPDATE `gameobject_template`
SET `Data10` = 223095
WHERE `entry` = 241908 AND `type` = 10 AND `displayId` = 10313
  AND `Data0` = 43 AND `Data10` = 0;
