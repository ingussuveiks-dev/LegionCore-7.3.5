-- Use the authored Libram model for the phased, spell-clickable quest book.
UPDATE `creature`
SET `modelid` = 63025
WHERE `guid` = 11317975 AND `id` = 92403 AND `map` = 0 AND `zoneId` = 139
  AND `areaId` = 2270 AND `phaseID` = '4690' AND `modelid` = 0
  AND EXISTS (SELECT 1 FROM `creature_template_wdb` WHERE `entry` = 92403 AND `DisplayId2` = 63025)
  AND EXISTS (SELECT 1 FROM `npc_spellclick_spells` WHERE `npc_entry` = 92403 AND `spell_id` = 183124);
