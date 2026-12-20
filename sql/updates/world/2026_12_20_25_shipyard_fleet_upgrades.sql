-- Restore the two original shipyard foremen as quest starters.
INSERT IGNORE INTO creature_queststarter (id,quest) VALUES
(93822,39067),(93822,39068),(94789,39245),(94789,39246);

-- A completed faction blockade opens the first upgrade.
UPDATE quest_template_addon
SET PrevQuestID=CASE ID WHEN 39067 THEN 39665 ELSE 39676 END
WHERE ID IN(39067,39245) AND PrevQuestID=0;

UPDATE quest_template AS quest
JOIN quest_template_locale AS english ON english.ID=quest.ID AND english.locale='enUS'
SET quest.LogTitle=COALESCE(quest.LogTitle,english.LogTitle),
    quest.LogDescription=COALESCE(quest.LogDescription,english.LogDescription),
    quest.QuestDescription=COALESCE(quest.QuestDescription,english.QuestDescription)
WHERE quest.ID IN(39067,39068,39245,39246) AND english.LogTitle<>'';

UPDATE quest_objectives AS objective
JOIN quest_objectives_locale AS english ON english.ID=objective.ID AND english.locale='enUS'
SET objective.Description=english.Description
WHERE objective.QuestID IN(39067,39068,39245,39246) AND objective.Description IS NULL AND english.Description<>'';
