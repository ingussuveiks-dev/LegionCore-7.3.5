-- Use the Stormwind City display map shared by the remaining scenario objectives.
UPDATE `scenario_poi` SET `WorldMapAreaID` = 301
WHERE `criteriaTreeId` = 48526 AND `BlobID` = 0 AND `MapID` = 0 AND `WorldMapAreaID` = 30;

-- The coded message itself is read from the player's bag. Only the guard search has a map point.
INSERT IGNORE INTO `scenario_poi` (`criteriaTreeId`, `BlobID`, `MapID`, `WorldMapAreaID`)
VALUES (49471, 0, 0, 301);

-- Existing in-world encounter positions, rounded to the integer POI coordinates sent to the client.
INSERT IGNORE INTO `scenario_poi_points` (`criteriaTreeId`, `id`, `idx`, `x`, `y`) VALUES
(48526, 0, 0, -9079, 424), -- Shaw at the Stormwind gates
(48531, 0, 0, -8854, 576), -- Elling Trias above the cheese shop
(48533, 0, 0, -8823, 658), -- The Trader's Hall and smoke bomb use area
(49471, 0, 0, -8869, 611), -- Suspicious City Guards in the Trade District
(48577, 0, 0, -8643, 422), -- Garona at the Pig and Whistle Tavern
(48597, 0, 0, -8635, 419), -- Locked tavern door
(48585, 0, 0, -8608, 394), -- Althea inside the tavern
(48587, 0, 0, -8343, 270), -- Keep garden entrance and Herald approach
(48589, 0, 0, -8322, 288), -- Melris Malagan in the garden
(48591, 0, 0, -8318, 284), -- The Kingslayers pedestal
(48593, 0, 0, -8428, 212); -- The portal back to Dalaran
