-- Preserve the custom Winter Veil chain and remove its obsolete offer from the unrelated Scarab event.
CREATE TABLE IF NOT EXISTS `_backup_20261204_event77_custom_winter_offer` LIKE `game_event_creature_quest`;

INSERT IGNORE INTO `_backup_20261204_event77_custom_winter_offer`
SELECT quest_offer.*
FROM `game_event_creature_quest` AS quest_offer
JOIN `game_event` AS event_info ON event_info.`eventEntry` = quest_offer.`eventEntry`
WHERE quest_offer.`eventEntry` = 77 AND quest_offer.`quest` = 90000 AND quest_offer.`id` IN (15745, 15746)
 AND event_info.`description` = 'Call of the Scarab (Alliance Flag)';

DELETE quest_offer
FROM `game_event_creature_quest` AS quest_offer
JOIN `_backup_20261204_event77_custom_winter_offer` AS saved_offer
 ON saved_offer.`eventEntry` = quest_offer.`eventEntry` AND saved_offer.`id` = quest_offer.`id` AND saved_offer.`quest` = quest_offer.`quest`
JOIN `game_event` AS event_info ON event_info.`eventEntry` = quest_offer.`eventEntry`
WHERE quest_offer.`eventEntry` = 77 AND quest_offer.`quest` = 90000 AND quest_offer.`id` IN (15745, 15746)
 AND event_info.`description` = 'Call of the Scarab (Alliance Flag)';
