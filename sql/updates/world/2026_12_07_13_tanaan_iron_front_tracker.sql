-- Match the existing daily tracking quests' repeatable and event flags.
UPDATE quest_template_addon SET SpecialFlags = SpecialFlags | 1 WHERE ID=38039 AND SpecialFlags=2;
