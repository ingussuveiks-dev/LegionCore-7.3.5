-- Shorten the wind along the corridor so the source and the garden-side landing are clear.
UPDATE `areatrigger_template`
SET `Radius` = 6, `RadiusTarget` = 6
WHERE `entry` = 7337 AND `spellId` = 215125 AND `customEntry` = 11785
  AND `Radius` = 9.5 AND `RadiusTarget` = 9.5;

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `spellId`, 'spell_kingslayers_fel_wind'
FROM `areatrigger_template`
WHERE `entry` = 7337 AND `spellId` = 215125 AND `customEntry` = 11785
  AND `Radius` = 6 AND `RadiusTarget` = 6;
