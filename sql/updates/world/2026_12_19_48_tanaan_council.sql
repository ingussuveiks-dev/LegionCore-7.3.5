-- Repair the current council breadcrumbs and retain the original accepted War Council variants.
UPDATE `quest_template`
SET `LogTitle`='To Tanaan!',
    `LogDescription`='Meet King Varian Wrynn at the Lunarfall Town Hall.',
    `QuestDescription`='King Wrynn has arrived at your town hall to discuss the campaign in Tanaan Jungle.',
    `QuestCompletionLog`='Report to King Varian Wrynn at the Lunarfall Town Hall.'
WHERE `ID`=40418 AND COALESCE(`LogTitle`,'')='';

UPDATE `quest_template`
SET `LogTitle`='To Tanaan!',
    `LogDescription`='Meet Warchief Vol\'jin at the Frostwall Town Hall.',
    `QuestDescription`='Vol\'jin is waiting in your town hall to discuss the campaign in Tanaan Jungle.',
    `QuestCompletionLog`='Report to Warchief Vol\'jin at the Frostwall Town Hall.'
WHERE `ID`=40417 AND COALESCE(`LogTitle`,'')='';

UPDATE `quest_template`
SET `LogTitle`='Garrison Campaign: War Council',
    `LogDescription`='Meet King Varian Wrynn at the Lunarfall Town Hall.',
    `QuestDescription`='Speak to King Wrynn about the planned attack on Tanaan Jungle.',
    `QuestCompletionLog`='Report to King Varian Wrynn at the Lunarfall Town Hall.'
WHERE `ID`=38253 AND COALESCE(`LogTitle`,'')='';

UPDATE `quest_template`
SET `LogTitle`='Garrison Campaign: War Council',
    `LogDescription`='Meet Warchief Vol\'jin at the Frostwall Town Hall.',
    `QuestDescription`='Meet Vol\'jin in Frostwall to discuss the planned attack on Tanaan Jungle.',
    `QuestCompletionLog`='Report to Warchief Vol\'jin at the Frostwall Town Hall.'
WHERE `ID`=38567 AND COALESCE(`LogTitle`,'')='';

UPDATE `spell_area` SET `quest_end`=40418, `quest_end_status`=1
WHERE `spell`=197203 AND `area`=7086 AND `quest_end`=0;

UPDATE `spell_area` SET `quest_end`=40417, `quest_end_status`=1
WHERE `spell`=197204 AND `area`=7004 AND `quest_end`=0;
