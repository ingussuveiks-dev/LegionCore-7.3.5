-- Restore the KTC platform presentation through the real Big Red Button.
UPDATE `gameobject_template`
SET `ScriptName` = 'go_lost_isles_oil_button'
WHERE `entry` = 205061 AND `type` = 22 AND `Data0` = 73892 AND `ScriptName` = '';

UPDATE `gameobject_template`
SET `ScriptName` = 'go_lost_isles_oil_fire'
WHERE `entry` = 202614 AND `type` = 5 AND `Data3` = 1 AND `ScriptName` = '';
