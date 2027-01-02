-- Activate Torvald's existing combat actions on the original Voldrune boss.
UPDATE `creature_template` SET `AIName`='SmartAI'
WHERE `entry`=27377 AND `AIName`='' AND `ScriptName`='';

-- Flame Breath uses the archived target for both effects. The 26972 client
-- also has a second Wing Buffet effect which must address the same Thane.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13
    AND ((`SourceEntry`=48619 AND `SourceGroup` IN (1,2)) OR (`SourceEntry`=48620 AND `SourceGroup`=2))
    AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=31 AND `ConditionTarget`=0
    AND `ConditionValue1`=3 AND `ConditionValue2`=27377 AND `ConditionValue3`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
    `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,48619,0,0,31,0,3,27377,0,0,0,'','Flamebringer - Flame Breath effect 0 targets Thane Torvald Eriksson'),
(13,2,48619,0,0,31,0,3,27377,0,0,0,'','Flamebringer - Flame Breath effect 1 targets Thane Torvald Eriksson'),
(13,2,48620,0,0,31,0,3,27377,0,0,0,'','Flamebringer - Wing Buffet damage targets Thane Torvald Eriksson');
