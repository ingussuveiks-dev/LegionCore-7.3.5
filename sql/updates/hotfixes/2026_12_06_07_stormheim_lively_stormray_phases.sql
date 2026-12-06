-- The three original Stormheim pool phase IDs are missing from the extracted Phase catalog.
-- Use the same flags as the adjacent 7.3.5 Stormray fishing phases 5601 and 5602.
INSERT IGNORE INTO `phase` (`ID`,`Flags`,`VerifiedBuild`) VALUES (5603,20,0),(5604,20,0),(5605,20,0);
