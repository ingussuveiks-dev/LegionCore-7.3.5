-- A normal Waste of Thyme attempt needs eight bundles from the shared plant.
UPDATE `quest_template` SET `ItemDrop1` = 49082, `ItemDropQuantity1` = 8
WHERE `ID` = 14263 AND `ItemDrop1` IN (0, 49082);
