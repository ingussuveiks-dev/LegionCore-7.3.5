-- The Cataclysm replacement follows the caravan delivery, alongside Supervisor Fizsprocket.
UPDATE quest_template_addon SET PrevQuestID = 751 WHERE ID = 26179 AND PrevQuestID = 0;

-- Historical logs retain their real turn-in. Morin offers the current seven-worker quest.
DELETE FROM creature_queststarter WHERE id = 2988 AND quest = 764;
