-- Retarget the original Interrupt Shutdown channels to the placed repair actors.
START TRANSACTION;

DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `ConditionTarget`=0
  AND `ConditionTypeOrReference`=31 AND `ConditionValue1`=3
  AND ((`SourceEntry`=35016 AND `ConditionValue2` IN (20209,20417,20418))
    OR (`SourceEntry`=35176 AND `ConditionValue2`=20440));

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,35016,0,0,31,0,3,20226,0,0,0,'','Sunfury Interrupt Shutdown: Netherstorm Repair Target'),
(13,1,35176,0,0,31,0,3,20226,0,0,0,'','Ara Interrupt Shutdown: Netherstorm Repair Target');

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(35016,'spell_manaforge_interrupt_shutdown'),(35176,'spell_manaforge_interrupt_shutdown');

COMMIT;
