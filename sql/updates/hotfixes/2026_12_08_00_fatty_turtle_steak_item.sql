START TRANSACTION;

-- The 26972 Item.db2 entry exists. Supplement its missing ItemSparse row using the documented quest item limits.
INSERT IGNORE INTO `item_sparse`
(`ID`, `AllowableRace`, `Display`, `Flags1`, `PriceRandomValue`, `PriceVariance`, `VendorStackCount`,
 `MaxCount`, `Stackable`, `AllowableClass`, `ItemLevel`, `OverallQualityID`, `RequiredLevel`, `Bonding`,
 `StatModifierBonusStat1`, `StatModifierBonusStat2`, `StatModifierBonusStat3`, `StatModifierBonusStat4`,
 `StatModifierBonusStat5`, `StatModifierBonusStat6`, `StatModifierBonusStat7`, `StatModifierBonusStat8`,
 `StatModifierBonusStat9`, `StatModifierBonusStat10`, `ExpansionID`, `VerifiedBuild`)
VALUES (101776, -1, 'Fatty Turtle Steak', 2048, 1, 1, 1, 60, 50, -1, 90, 1, 86, 4,
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 4, 0);

SET @fatty_turtle_steak_hotfix_id = (SELECT COALESCE(MAX(`Id`), 0) + 1 FROM `hotfix_data`);
SET @fatty_turtle_steak_existing_notice = (SELECT COUNT(*) FROM `hotfix_data` WHERE `TableHash` = 2442913102 AND `RecordID` = 101776);
INSERT INTO `hotfix_data` (`Id`, `TableHash`, `RecordID`, `Timestamp`, `Deleted`)
SELECT @fatty_turtle_steak_hotfix_id, 2442913102, 101776, 0, 0
WHERE EXISTS (SELECT 1 FROM `item_sparse` WHERE `ID` = 101776)
  AND @fatty_turtle_steak_existing_notice = 0;

COMMIT;
