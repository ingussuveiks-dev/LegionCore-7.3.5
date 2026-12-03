-- Restore Kota Blend's original remote turn-in and item tracker flags.
-- The 30825 variant already has remote turn-in and keeps its own flags.
UPDATE `quest_template` SET `Flags` = 0x10070008
WHERE `ID` = 30744 AND `Flags` = 0 AND `StartItem` = 81054 AND `RewardNextQuest` = 30746;
