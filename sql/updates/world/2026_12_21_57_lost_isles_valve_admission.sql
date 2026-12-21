-- Tie the four oil platform valves to Release the Valves.
-- Keep the original open lock, steam spell, and autoclose behavior.
UPDATE `gameobject_template`
SET `Data1` = 25204
WHERE `entry` IN (202609, 202610, 202611, 202612)
  AND `type` = 10
  AND `Data0` = 1690 AND `Data1` = 0 AND `Data2` = 0
  AND `Data3` = 1000 AND `Data10` = 73838;
