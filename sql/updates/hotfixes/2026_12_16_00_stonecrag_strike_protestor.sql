START TRANSACTION;

-- Strike Broken Scene has five copies of Summon Goblin Protestor (161958),
-- plus the foreman and the speaking excavator. Restore the unused sixth
-- protester in the slot that refers to the undefined 161990. These are the
-- native 26972 fields of record 227370 with only its trigger changed.
INSERT INTO `spell_effect`
(`ID`, `Effect`, `EffectBasePoints`, `EffectIndex`, `EffectAura`, `DifficultyID`, `EffectAmplitude`,
 `EffectAuraPeriod`, `EffectBonusCoefficient`, `EffectChainAmplitude`, `EffectChainTargets`, `EffectDieSides`,
 `EffectItemType`, `EffectMechanic`, `EffectPointsPerResource`, `EffectRealPointsPerLevel`, `EffectTriggerSpell`,
 `EffectPosFacing`, `EffectAttributes`, `BonusCoefficientFromAP`, `PvpMultiplier`, `Coefficient`,
 `Variance`, `ResourceCoefficient`, `GroupSizeBasePointsCoefficient`, `EffectSpellClassMask1`, `EffectSpellClassMask2`,
 `EffectSpellClassMask3`, `EffectSpellClassMask4`, `EffectMiscValue1`, `EffectMiscValue2`, `EffectRadiusIndex1`,
 `EffectRadiusIndex2`, `ImplicitTarget1`, `ImplicitTarget2`, `SpellID`, `VerifiedBuild`)
VALUES (227370, 140, 0, 7, 0, 0, 0,
        0, 0, 1, 0, 0,
        0, 0, 0, 0, 161958,
        0, 0, 0, 1, 0,
        0, 0, 1, 0, 0,
        0, 0, 0, 0, 0,
        0, 1, 0, 161977, 26972)
ON DUPLICATE KEY UPDATE `ID` = `spell_effect`.`ID`;

SET @stonecrag_hotfix_id = (SELECT COALESCE(MAX(`Id`),0) + 1 FROM `hotfix_data`);
INSERT INTO `hotfix_data` (`Id`, `TableHash`, `RecordID`, `Timestamp`, `Deleted`)
SELECT @stonecrag_hotfix_id, 4030871717, 227370, 0, 0
WHERE EXISTS (SELECT 1 FROM `spell_effect`
              WHERE `ID` = 227370 AND `SpellID` = 161977 AND `Effect` = 140
                AND `EffectIndex` = 7 AND `EffectTriggerSpell` = 161958)
  AND NOT EXISTS (SELECT 1 FROM `hotfix_data` WHERE `TableHash` = 4030871717 AND `RecordID` = 227370);

COMMIT;
