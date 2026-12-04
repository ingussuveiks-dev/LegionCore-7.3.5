-- Legion LFG declares both 1148 modes but its MapDifficulty catalog omits the map.
-- Restore one-player modes with no reset or lockout, using unused server hotfix IDs.
INSERT IGNORE INTO `map_difficulty`
 (`ID`,`Message`,`DifficultyID`,`ResetInterval`,`MaxPlayers`,`LockID`,`Flags`,
  `ItemContext`,`ItemContextPickerID`,`MapID`,`VerifiedBuild`) VALUES
 (4100,'',1,0,1,0,0,0,0,1148,26972),
 (4101,'',12,0,1,0,0,0,0,1148,26972);
