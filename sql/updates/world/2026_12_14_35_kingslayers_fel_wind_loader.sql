-- The Fel Wind template already supplies the native movement actions through windSpeed.
-- Remove only the two redundant zero-spell rows added by migration 34.
DELETE FROM `areatrigger_actions`
WHERE `entry` = 7337 AND `customEntry` = 11785 AND `spellId` = 0 AND `targetFlags` = 8
  AND ((`id` = 0 AND `moment` = 1 AND `actionType` = 6 AND `comment` = 'Kingslayers - apply Fel Wind on entering')
    OR (`id` = 1 AND `moment` = 34 AND `actionType` = 7 AND `comment` = 'Kingslayers - remove Fel Wind on leaving or cleanup'));
