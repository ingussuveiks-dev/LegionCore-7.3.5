-- Remove the stray Alliance Engineer Hexascrub copy from the Horde Tenebrous Cavern.
-- Darkbreak Cove 159236 and Fiasco Sizzlegrin 159239 retain their own placement and quests.
DELETE FROM `creature`
WHERE `guid`=159235 AND `id`=41666 AND `map`=0 AND `zoneId`=5145 AND `areaId`=4975;
