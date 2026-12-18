-- The released duel follows the final Brood of Onyxia quest.
UPDATE `quest_template_addon`
SET `PrevQuestID` = IF(`PrevQuestID` = 0, 27415, `PrevQuestID`), `SpecialFlags` = `SpecialFlags` | 2
WHERE `ID` = 27418;

-- Retain Mok'Morokk's original Wide Swipe SmartAI row.
UPDATE `creature_template`
SET `AIName` = 'SmartAI', `ScriptName` = 'npc_dustwallow_mok_morokk'
WHERE `entry` = 4500 AND `ScriptName` = '' AND `AIName` IN ('', 'SmartAI');
