-- Khadgar offers the fleet branch from the same dock as the Final Assault turn-in.
INSERT IGNORE INTO creature_queststarter (id,quest) VALUES (92213,39057);

UPDATE quest_template_addon SET PrevQuestID=37841
WHERE ID=39057 AND PrevQuestID=0;

UPDATE quest_template q
JOIN quest_template_locale l ON l.ID=q.ID AND l.locale='enUS'
SET q.LogTitle=COALESCE(q.LogTitle,l.LogTitle),
    q.LogDescription=COALESCE(q.LogDescription,l.LogDescription),
    q.QuestDescription=COALESCE(q.QuestDescription,l.QuestDescription)
WHERE q.ID=39057 AND l.LogTitle<>'';
