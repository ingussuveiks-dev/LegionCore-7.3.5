-- Thisalee sends both factions home after all three Cragplume assignments have been turned in.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceGroup`=0 AND `SourceId`=0
  AND `ElseGroup`=0 AND `SourceEntry` IN(34341,34410) AND `ConditionTypeOrReference`=8
  AND `ConditionTarget`=0 AND `ConditionValue1` IN(34338,34339,34340) AND `NegativeCondition`=0;
INSERT INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,34341,0,0,8,0,34338,0,0,0,0,'','The Beating Heart: Horde has turned in The Descent'),
(19,0,34341,0,0,8,0,34339,0,0,0,0,'','The Beating Heart: Horde has turned in A Goren''s Feast'),
(19,0,34341,0,0,8,0,34340,0,0,0,0,'','The Beating Heart: Horde has turned in Heating Up'),
(19,0,34410,0,0,8,0,34338,0,0,0,0,'','The Beating Heart: Alliance has turned in The Descent'),
(19,0,34410,0,0,8,0,34339,0,0,0,0,'','The Beating Heart: Alliance has turned in A Goren''s Feast'),
(19,0,34410,0,0,8,0,34340,0,0,0,0,'','The Beating Heart: Alliance has turned in Heating Up');
