-- Draenor Challenge Mode ended in 7.0.3. Remove the remaining offer for the retired Ner'zhul challenge.
DELETE starter
FROM creature_queststarter AS starter
JOIN quest_template AS quest ON quest.ID=starter.quest
WHERE starter.id=88161 AND starter.quest=37263 AND quest.QuestInfoID=85 AND quest.MinLevel=100;
