-- Khadgar offers the chart hunt after the completed Command of the Seas.
INSERT IGNORE INTO creature_queststarter (id,quest) VALUES (92213,39697);
UPDATE quest_template q
JOIN quest_template_locale l ON l.ID=q.ID AND l.locale='enUS'
SET q.LogTitle=COALESCE(q.LogTitle,l.LogTitle),
    q.LogDescription=COALESCE(q.LogDescription,l.LogDescription),
    q.QuestDescription=COALESCE(q.QuestDescription,l.QuestDescription)
WHERE q.ID=39697 AND l.LogTitle<>'';
