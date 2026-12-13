-- Vaandaam offers his Alliance recruitment once Kor'gall's axe has been turned in.
INSERT IGNORE INTO creature_queststarter (id, quest) VALUES (79337,35883);
UPDATE quest_template_addon SET PrevQuestID=34703 WHERE ID=35883 AND PrevQuestID=0;
