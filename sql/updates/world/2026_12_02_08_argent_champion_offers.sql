-- Eadric opens the non-death-knight Champion dailies after the introduction.
-- The original daily race masks and the Scourgebane-specific offers stay separate.
START TRANSACTION;

UPDATE `quest_template_addon`
SET `PrevQuestID`=13794,`AllowableClasses`=4063
WHERE ((`ID` IN(13789,13790,13861) AND `PrevQuestID`=13700)
    OR (`ID` IN(13810,13811,13862) AND `PrevQuestID`=13701))
  AND `AllowableClasses`=0;

-- Legion also has Monks and Demon Hunters. Only death knights take the
-- Scourgebane branch, whose existing native conditions already accept any city.
UPDATE `quest_template_addon` SET `AllowableClasses`=4063 WHERE `ID`=13794 AND `AllowableClasses`=1503;
UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID`=13795 AND `PrevQuestID`=13702 AND `AllowableClasses`=32;

-- Cellian has only the two Eadric offers. His tent companions already use
-- the shared tournament phase, while the actual quest gates control offers.
UPDATE `creature` SET `phaseMask`=1
WHERE `guid`=36167 AND `id`=33763 AND `map`=571 AND `phaseMask`=2 AND `PhaseId`='';

COMMIT;
