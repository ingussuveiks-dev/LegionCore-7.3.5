-- The original Pandaria Challenge Mode season ended before Legion.
-- Preserve the templates and receiving relations for existing quest logs.
DELETE FROM `creature_queststarter`
WHERE (`id` = 63994 AND `quest` IN (31519, 31520, 31522, 31523, 31524, 31525, 31526, 31527, 31528))
   OR (`id` = 64028 AND `quest` IN (31998, 32000, 32001, 32002, 32003, 32004, 32005, 32006, 32007));

-- These card challenges belong to the retired pre-Legion Brawler's Guild
-- quest series. The Season 3 fights and returning characters use other IDs.
DELETE FROM `creature_queststarter`
WHERE `id` IN (70751, 70752)
  AND `quest` IN (32837, 32839, 32841, 32843, 32845, 32847, 32849, 32851, 32853, 32855, 32857, 32859);
