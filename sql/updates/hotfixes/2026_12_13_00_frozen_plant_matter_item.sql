START TRANSACTION;

-- Supply the documented quest item properties when 26972 has Item.db2 but no usable ItemSparse record.
INSERT IGNORE INTO `item_sparse`
(`ID`,`AllowableRace`,`Display`,`PriceRandomValue`,`PriceVariance`,`VendorStackCount`,
 `Stackable`,`AllowableClass`,`ItemLevel`,`OverallQualityID`,`Bonding`,
 `StatModifierBonusStat1`,`StatModifierBonusStat2`,`StatModifierBonusStat3`,`StatModifierBonusStat4`,
 `StatModifierBonusStat5`,`StatModifierBonusStat6`,`StatModifierBonusStat7`,`StatModifierBonusStat8`,
 `StatModifierBonusStat9`,`StatModifierBonusStat10`,`ExpansionID`,`VerifiedBuild`)
VALUES (112266,-1,'Frozen Plant Matter',1,1,1,50,-1,1,1,4,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,5,0);

SET @icevine_hotfix_id = (SELECT COALESCE(MAX(`Id`),0) + 1 FROM `hotfix_data`);
SET @icevine_existing_notice = (SELECT COUNT(*) FROM `hotfix_data` WHERE `TableHash`=2442913102 AND `RecordID`=112266 AND `Deleted`=0);
INSERT INTO `hotfix_data` (`Id`,`TableHash`,`RecordID`,`Timestamp`,`Deleted`)
SELECT @icevine_hotfix_id,2442913102,112266,0,0 WHERE @icevine_existing_notice=0
AND EXISTS (SELECT 1 FROM `item_sparse` WHERE `ID`=112266);

COMMIT;
