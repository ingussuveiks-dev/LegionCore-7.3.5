-- Venison can roll in pairs. A zero drop quantity lets native cleanup remove the entire leftover stack.
UPDATE `quest_template` SET `ItemDrop1` = 47038, `ItemDropQuantity1` = 0
WHERE `ID` = 14118 AND `ItemDrop1` IN (0, 47038);
