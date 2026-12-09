-- The Alliance Engineering introduction and its salvage follow-up require Engineering.
START TRANSACTION;

UPDATE `quest_template` SET `AllowableRaces`=824181837
WHERE `ID` IN (36286,36287) AND `AllowableRaces`=18446744073709551615;

UPDATE `quest_template_addon` SET `RequiredSkillID`=202, `RequiredSkillPoints`=1
WHERE `ID` IN (36286,36287) AND `RequiredSkillID`=0 AND `RequiredSkillPoints`=0;

-- Apply the original transponder's requirements to every eligible loot source.
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (30,1,115278,0,0,6,0,469,0,0,0,0,'','Gnomish Location Transponder drops for Alliance'),
    (30,1,115278,0,0,7,0,202,1,0,0,0,'','Gnomish Location Transponder requires Engineering (1)');

COMMIT;
