-- The original Frostwall conversations remain available until their own objective is earned.
INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
    `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
    `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (15,80225,0,0,0,9,0,34824,0,0,0,0,'','Skaggit offers the peon order during What We Got'),
    (15,80225,0,0,0,41,0,34824,80225,1,1,0,'','Skaggit stops offering an already issued peon order'),
    (15,86775,0,0,0,9,0,34824,0,0,0,0,'','Senior Peon II offers the summons during What We Got'),
    (15,86775,0,0,0,41,0,34824,86775,1,1,0,'','Senior Peon II stops offering an already acknowledged summons'),
    (22,1,80225,0,0,9,0,34824,0,0,0,0,'','Skaggit checks the player still needs What We Got'),
    (22,1,80225,0,0,41,0,34824,80225,1,1,0,'','Skaggit ignores a repeated selection after credit'),
    (22,1,86775,0,0,9,0,34824,0,0,0,0,'','Senior Peon II checks the player still needs What We Got'),
    (22,1,86775,0,0,41,0,34824,86775,1,1,0,'','Senior Peon II ignores a repeated selection after credit');
