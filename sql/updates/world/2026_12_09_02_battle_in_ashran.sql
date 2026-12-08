UPDATE `quest_template` q JOIN `quest_template_locale` l ON l.`ID`=q.`ID` AND l.`locale`='enUS'
SET q.`LogTitle`=COALESCE(q.`LogTitle`,l.`LogTitle`), q.`LogDescription`=COALESCE(q.`LogDescription`,l.`LogDescription`),
    q.`QuestDescription`=COALESCE(q.`QuestDescription`,l.`QuestDescription`),
    q.`QuestCompletionLog`=COALESCE(q.`QuestCompletionLog`,l.`QuestCompletionLog`)
WHERE q.`ID` IN (36684,36698);

UPDATE `quest_template` SET `AllowableRaces`=CASE `ID` WHEN 36684 THEN 824181837 ELSE 234881970 END
WHERE `ID` IN (36684,36698);

UPDATE `quest_template_addon` SET `ExclusiveGroup`=36648, `SpecialFlags`=`SpecialFlags` | 1
WHERE `ID` IN (36684,36698) AND `ExclusiveGroup`=0;
