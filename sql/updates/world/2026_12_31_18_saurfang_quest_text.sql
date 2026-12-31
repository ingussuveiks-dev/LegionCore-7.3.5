-- Align the base English quest with its existing Legion enUS localization.
UPDATE quest_template q
JOIN quest_template_locale l ON l.ID = q.ID AND l.locale = 'enUS' AND l.VerifiedBuild = 26124
SET q.LogTitle = l.LogTitle,
    q.LogDescription = l.LogDescription,
    q.QuestDescription = l.QuestDescription,
    q.QuestCompletionLog = l.QuestCompletionLog
WHERE q.ID = 26798 AND q.LogTitle = 'The Warchief Will be Pleased'
    AND l.LogTitle = 'Saurfang Will be Pleased' AND l.QuestDescription LIKE '%Saurfang%';
