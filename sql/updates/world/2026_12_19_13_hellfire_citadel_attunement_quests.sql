START TRANSACTION;

-- Restore the 7.3.5 quest text from the TDB 735.00 template rows.
UPDATE `quest_template`
SET `LogTitle` = 'The Fel Spire',
    `LogDescription` = CONCAT('Collect 4 Fel Essences from Mannoroth in Hellfire Citadel on ',
        CASE `ID` WHEN 39502 THEN 'Normal' WHEN 39504 THEN 'Heroic' WHEN 39505 THEN 'Mythic' END, ' difficulty.'),
    `QuestDescription` = 'This would all be so much simpler if we could just teleport directly to the top of the Citadel, where Gul''dan works his dark magic, wouldn''t it? But while demonic power fills the halls, my magic cannot penetrate to such heights.$B$BIf only I had powerful Fel Essences to work with, I could attune my magic to their defenses and bypass them. But the only place you might find such concentrated fel energy would be atop the Citadel itself. What a conundrum....'
WHERE `ID` IN (39502, 39504, 39505);

-- Khadgar offers both attunements. The first is a raid quest with no profession requirement.
UPDATE `quest_template_addon` SET `RequiredSkillID` = 0, `RequiredSkillPoints` = 0
WHERE `ID` IN (39499, 39501) AND `RequiredSkillID` = 164 AND `RequiredSkillPoints` = 1;

DELETE FROM `creature_queststarter` WHERE `id` = 95659 AND `quest` IN (39502, 39504, 39505);
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES (95659, 39502), (95659, 39504), (95659, 39505);

-- Quest acceptance only. Prior turn-ins and the native ender relations remain available for saved logs.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 19 AND `SourceGroup` = 0 AND `SourceId` = 0
    AND `SourceEntry` IN (39499, 39500, 39501, 39502, 39504, 39505)
    AND `Comment` LIKE 'Hellfire Citadel attunement: %';
INSERT INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`,
 `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES
(19, 0, 39499, 0, 0, 22, 0, 1448, 0, 0, 0, 0, '', 'Hellfire Citadel attunement: raid map'),
(19, 0, 39500, 0, 0, 22, 0, 1448, 0, 0, 0, 0, '', 'Hellfire Citadel attunement: raid map'),
(19, 0, 39501, 0, 0, 22, 0, 1448, 0, 0, 0, 0, '', 'Hellfire Citadel attunement: raid map'),
(19, 0, 39502, 0, 0, 22, 0, 1448, 0, 0, 0, 0, '', 'Hellfire Citadel attunement: raid map'),
(19, 0, 39504, 0, 0, 22, 0, 1448, 0, 0, 0, 0, '', 'Hellfire Citadel attunement: raid map'),
(19, 0, 39505, 0, 0, 22, 0, 1448, 0, 0, 0, 0, '', 'Hellfire Citadel attunement: raid map'),
(19, 0, 39499, 0, 0, 19, 0, 16384, 0, 0, 0, 0, '', 'Hellfire Citadel attunement: Normal'),
(19, 0, 39500, 0, 0, 19, 0, 32768, 0, 0, 0, 0, '', 'Hellfire Citadel attunement: Heroic'),
(19, 0, 39501, 0, 0, 19, 0, 65536, 0, 0, 0, 0, '', 'Hellfire Citadel attunement: Mythic'),
(19, 0, 39502, 0, 0, 19, 0, 16384, 0, 0, 0, 0, '', 'Hellfire Citadel attunement: Normal'),
(19, 0, 39504, 0, 0, 19, 0, 32768, 0, 0, 0, 0, '', 'Hellfire Citadel attunement: Heroic'),
(19, 0, 39505, 0, 0, 19, 0, 65536, 0, 0, 0, 0, '', 'Hellfire Citadel attunement: Mythic'),
(19, 0, 39499, 0, 0, 13, 0, 1785, 1, 0, 0, 0, '', 'Hellfire Citadel attunement: defeat Iron Reaver'),
(19, 0, 39500, 0, 0, 13, 0, 1785, 1, 0, 0, 0, '', 'Hellfire Citadel attunement: defeat Iron Reaver'),
(19, 0, 39501, 0, 0, 13, 0, 1785, 1, 0, 0, 0, '', 'Hellfire Citadel attunement: defeat Iron Reaver'),
(19, 0, 39502, 0, 0, 8, 0, 39499, 0, 0, 0, 0, '', 'Hellfire Citadel attunement: finish Normal Well of Souls'),
(19, 0, 39504, 0, 0, 8, 0, 39500, 0, 0, 0, 0, '', 'Hellfire Citadel attunement: finish Heroic Well of Souls'),
(19, 0, 39505, 0, 0, 8, 0, 39501, 0, 0, 0, 0, '', 'Hellfire Citadel attunement: finish Mythic Well of Souls');

COMMIT;
