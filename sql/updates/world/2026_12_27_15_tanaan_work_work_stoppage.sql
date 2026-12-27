-- Restore the archived 7.3.5 quest text and use the existing Renegade Ironworker.
UPDATE `quest_template`
SET `LogTitle`='Work Work Stoppage',
    `LogDescription`='Bring $1oa Apexis Crystals to the Renegade Ironworker.',
    `QuestDescription`='We''ve had enough! The working conditions in the Foundry are intolerable with all the fire and the ogron and the flames and the fire elementals and infernos and marauding adventurers! But especially the heat.$b$bI''ve had enough! Me and the boys are going to start a work stoppage but we need to hire some security muscle and the only goon from Highmaul I could get to agree to the job only takes payment in Apexis Crystals.'
WHERE `ID`=40237 AND `LogTitle` IS NULL;

INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`)
SELECT `id`, `quest` FROM `creature_questender` WHERE `id`=99183 AND `quest`=40237;

-- The exchange is available during the matching collection stage.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
(19,0,40237,0,0,9,0,36013,0,0,0,0,'','Work Work Stoppage requires Might of the Elemental Lords in progress'),
(19,0,40237,0,1,28,0,36013,0,0,0,0,'','Work Work Stoppage also allows Might of the Elemental Lords complete and awaiting turn-in');
