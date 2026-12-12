-- Burning Blade Sword 230948 already starts the same trial for both factions.
-- The original, unplaced Alliance template uses 162725 for its blade-pulled milestone.
INSERT INTO `spell_linked_spell` (`spell_trigger`, `spell_effect`, `type`, `comment`)
VALUES (162272, 162725, 0, 'Burning Blade Sword: award the original Alliance blade-pulled milestone')
ON DUPLICATE KEY UPDATE `comment` = 'Burning Blade Sword: award the original Alliance blade-pulled milestone';
