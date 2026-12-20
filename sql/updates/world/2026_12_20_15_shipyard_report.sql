-- The original assault base commanders send each faction back to its own shipyard foreman.
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (90309,39422),(90481,39423);

UPDATE `quest_template_addon` SET `PrevQuestID`=38445 WHERE `ID`=39422 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=37935 WHERE `ID`=39423 AND `PrevQuestID`=0;

-- Players who have already turned in Naval Commander have no need for the breadcrumb.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`) VALUES
(19,0,39422,0,0,8,0,39056,0,0,1,'Shipyard Report: hide the Alliance breadcrumb after Naval Commander'),
(19,0,39423,0,0,8,0,39243,0,0,1,'Shipyard Report: hide the Horde breadcrumb after Naval Commander');

-- Restore English quest text from TDB 735.00.
UPDATE `quest_template`
SET `LogTitle`='Shipyard Report',
    `LogDescription`='Return to your shipyard in Lunarfall.',
    `QuestDescription`='Commander!  We have received reports from the shipyard that things are getting serious.  Can you head back to Lunarfall and check in with Merreck?  Every ship we build gives us another advantage over Gul''dan''s new Horde.',
    `QuestCompletionLog`='Return to your shipyard and meet with Merreck.',
    `PortraitGiverText`='Merreck Vonder'
WHERE `ID`=39422 AND `LogTitle` IS NULL;

UPDATE `quest_template`
SET `LogTitle`='Shipyard Report',
    `LogDescription`='Return to your shipyard in Frostwall.',
    `QuestDescription`='Commander!  We have received reports from the shipyard that things are getting serious.  Can you head back to Frostwall and check in with Rolosh?  Every ship we build gives us another advantage over Gul''dan''s new Horde.',
    `QuestCompletionLog`='Return to your shipyard and meet with Rolosh.',
    `PortraitGiverText`='Rolosh Wavechaser'
WHERE `ID`=39423 AND `LogTitle` IS NULL;

UPDATE `quest_offer_reward` SET `RewardText`='We have been waiting for you, Commander.'
WHERE `ID`=39423 AND `RewardText`='?? ????? ????, ????????.';
