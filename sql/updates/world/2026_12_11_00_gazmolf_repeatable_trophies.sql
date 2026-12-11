-- Gazmolf's nine rare-creature trophies are repeatable item exchanges.
UPDATE `quest_template_addon`
SET `SpecialFlags` = `SpecialFlags` | 1
WHERE `ID` IN (37210, 37211, 37221, 37222, 37223, 37224, 37225, 37226, 37520);
