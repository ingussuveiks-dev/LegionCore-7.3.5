-- The original tables sit above the faction docks. These placements use the 6.2 route pins and the Legion shipyard terrain.
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(25394125,94399,1473,6719,7706,1,1,'',2137.82,379.35,16.3735,1.57,120),
(25394126,93822,1473,6719,7706,1,1,'',2135.82,381.35,16.3503,5.50,120),
(25394127,94398,1474,6720,7703,1,1,'',5382.31,4935.07,35.4765,3.14,120),
(25394128,94789,1474,6720,7703,1,1,'',5379.05,4933.24,35.411,0.51,120);

UPDATE `creature_template` SET `npcflag2`=(`npcflag2` & ~32) | 64, `ScriptName`='npc_draenor_fleet_command_table'
WHERE `entry` IN(94398,94399) AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_draenor_naval_foreman'
WHERE `entry` IN(93822,94789) AND `ScriptName`='';

INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (93822,39056),(94789,39243);
-- Shipyard Report is a return breadcrumb. An owner who skipped it can return after the invasion.
UPDATE `quest_template_addon` SET `PrevQuestID`=38435 WHERE `ID`=39056 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=37889 WHERE `ID`=39243 AND `PrevQuestID`=0;

UPDATE `quest_template`
SET `LogTitle`='Naval Commander',
    `LogDescription`='Find Merreck Vonder in your Shipyard and complete a Naval Mission.',
    `QuestDescription`='We have come a long way in a short time on this shipyard, $n.  Now it''s time to run our first naval mission and control the seas of Draenor!$b$bI will need to setup shop from a high vantage point to plan out these seafaring missions.  Meet me near the shipyard entrance and we can get started.'
WHERE `ID`=39056 AND `LogTitle` IS NULL;

UPDATE `quest_template`
SET `LogTitle`='Naval Commander',
    `LogDescription`='Find Rolosh Wavechaser at your shipyard and complete a Naval Mission.',
    `QuestDescription`='You''re a natural at this, $n. You''ve got the salt in your veins. Now it''s time to run our first naval mission and control the seas of Draenor!$b$bYou will want a high vantage point to plan out these seafaring missions.  I know a good spot just up the path behind us. Meet me near the shipyard entrance and we can get started on our first mission.'
WHERE `ID`=39243 AND `LogTitle` IS NULL;

INSERT IGNORE INTO `quest_offer_reward_locale` (`ID`,`Locale`,`OfferRewardText`,`VerifiedBuild`)
SELECT `ID`,'ruRU',`RewardText`,`VerifiedBuild` FROM `quest_offer_reward`
WHERE `ID` IN(39056,39243) AND `VerifiedBuild`=20779;

UPDATE `quest_offer_reward` AS `reward`
JOIN `quest_offer_reward_locale` AS `english` ON `english`.`ID`=`reward`.`ID` AND `english`.`Locale`='enUS'
SET `reward`.`RewardText`=`english`.`OfferRewardText`
WHERE `reward`.`ID` IN(39056,39243) AND `reward`.`VerifiedBuild`=20779 AND `english`.`OfferRewardText`<>'';
