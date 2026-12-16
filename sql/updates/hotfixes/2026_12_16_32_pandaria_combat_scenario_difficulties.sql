-- The 26972 LFG catalog offers these maps in both three-player scenario modes.
-- Their MapDifficulty rows are absent. Use the no-lockout settings of the
-- contemporary scenario entries and the party size declared by LFG.
INSERT IGNORE INTO `map_difficulty`
    (`ID`,`Message`,`DifficultyID`,`ResetInterval`,`MaxPlayers`,`LockID`,`Flags`,
    `ItemContext`,`ItemContextPickerID`,`MapID`,`VerifiedBuild`) VALUES
    (4110,'',11,0,3,0,0,0,0,1005,26972),
    (4111,'',12,0,3,0,0,0,0,1005,26972),
    (4112,'',11,0,3,0,0,0,0,1030,26972),
    (4113,'',12,0,3,0,0,0,0,1030,26972),
    (4114,'',11,0,3,0,0,0,0,1099,26972),
    (4115,'',12,0,3,0,0,0,0,1099,26972),
    (4116,'',11,0,3,0,0,0,0,1130,26972),
    (4117,'',12,0,3,0,0,0,0,1130,26972),
    (4118,'',11,0,3,0,0,0,0,1131,26972),
    (4119,'',12,0,3,0,0,0,0,1131,26972),
    (4120,'',11,0,3,0,0,0,0,1144,26972),
    (4121,'',12,0,3,0,0,0,0,1144,26972);
