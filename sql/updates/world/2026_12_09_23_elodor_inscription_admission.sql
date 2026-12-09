-- Sha'la and Master Ardule's introduction is for Alliance scribes.
START TRANSACTION;

UPDATE `quest_template` SET `AllowableRaces`=824181837
WHERE `ID` IN (36239,36240,36241) AND `AllowableRaces`=18446744073709551615;

UPDATE `quest_template_addon` SET `RequiredSkillID`=773, `RequiredSkillPoints`=1
WHERE `ID` IN (36239,36240,36241) AND `RequiredSkillID`=0 AND `RequiredSkillPoints`=0;

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (30,1,114984,0,0,6,0,469,0,0,0,0,'','Mysterious Satchel drops for Alliance'),
    (30,1,114984,0,0,7,0,773,1,0,0,0,'','Mysterious Satchel requires Inscription (1)');

COMMIT;
