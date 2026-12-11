-- The three Morketh objectives gate the same Horde quest offer.
DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId` = 19 AND `SourceGroup` = 0 AND `SourceEntry` = 34870
  AND `SourceId` = 0 AND `ElseGroup` = 0 AND `ConditionTypeOrReference` = 8
  AND `ConditionTarget` = 0 AND `ConditionValue1` = 34860
  AND `ConditionValue2` = 0 AND `ConditionValue3` = 0 AND `NegativeCondition` = 0;
INSERT INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (19,0,34870,0,0,8,0,34860,0,0,0,0,'','The Lord of the Gordunni requires Supply Recovery');
