-- Restore the archived 7.3.5 quest text and use Kluk'kluk's existing turn-in actor.
UPDATE `quest_template`
SET `LogTitle`='Abrogator Arbitrator',
    `LogDescription`='Kluk''kluk wants you to bring him $1oa Apexis Crystals.',
    `QuestDescription`='Da bums in Highmaul refuse to see dey are on da way out. Me, I''m gettin'' while da gettin'' is good. Da sooner youse bring me a bunch of Apexis Crystals, da sooner I can get off dis stupid island. Da amount required is very precise!'
WHERE `ID`=40235 AND `LogTitle` IS NULL;

INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`)
SELECT `id`, `quest` FROM `creature_questender` WHERE `id`=99180 AND `quest`=40235;

-- A character may start the exchange while Legacy is in the quest log, including before turning it in.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
(19,0,40235,0,0,9,0,35998,0,0,0,0,'','Abrogator Arbitrator requires Legacy in progress'),
(19,0,40235,0,1,28,0,35998,0,0,0,0,'','Abrogator Arbitrator also allows Legacy complete and awaiting turn-in');
