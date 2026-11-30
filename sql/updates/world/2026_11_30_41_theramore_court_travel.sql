START TRANSACTION;

UPDATE `creature_template` SET `ScriptName`='npc_theramore_court_travel'
WHERE `entry` IN (4968,2708) AND `ScriptName`='' AND `AIName`='' AND (`NpcFlag` & 3)=3;

-- Legion's placed King Anduin already receives Proof of Treachery.
-- He also offers its existing follow-up when Proof of Treachery was rewarded.
INSERT INTO `creature_queststarter` (`id`,`quest`)
SELECT 107574,27241
FROM DUAL
WHERE EXISTS (SELECT 1 FROM `creature_questender` WHERE `id`=107574 AND `quest`=27240)
  AND EXISTS (SELECT 1 FROM `quest_template_addon` WHERE `ID`=27241 AND `PrevQuestID`=27240)
  AND NOT EXISTS (SELECT 1 FROM `creature_queststarter` WHERE `id`=107574 AND `quest`=27241);

UPDATE `quest_template`
SET `LogDescription`=REPLACE(`LogDescription`,'King Varian Wrynn','King Anduin Wrynn'),
    `QuestDescription`=REPLACE(REPLACE(`QuestDescription`,'King Varian Wrynn','King Anduin Wrynn'),'his kidnapping','his father''s kidnapping')
WHERE `ID`=27240 AND `LogDescription` LIKE '%King Varian Wrynn%';

COMMIT;
