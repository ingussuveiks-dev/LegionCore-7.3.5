-- Chip and Candy each have two mutually exclusive stories in Legion.
UPDATE quest_template_addon SET ExclusiveGroup = 25202
WHERE ID IN (25202,25203) AND PrevQuestID = 25200 AND ExclusiveGroup = 0;

UPDATE quest_template_addon SET ExclusiveGroup = 25243
WHERE ID IN (25243,25244) AND PrevQuestID = 25213 AND NextQuestID = 25251 AND ExclusiveGroup = -25214;

UPDATE quest_template_addon SET ExclusiveGroup = 0
WHERE ID = 25214 AND PrevQuestID = 25213 AND NextQuestID = 25251 AND ExclusiveGroup = -25214;

UPDATE quest_template_addon SET PrevQuestID = 25214
WHERE ID = 25251 AND PrevQuestID = 25244 AND NextQuestID = 25265 AND ExclusiveGroup = 0;

-- Restrict new offers by the Legion story branch. Existing quest logs can still be rewarded.
INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3,
    NegativeCondition, ErrorTextId, ScriptName, Comment)
VALUES
    (19,0,25202,0,0,20,0,1,0,0,0,0,'','The Fastest Way to His Heart - female goblin story'),
    (19,0,25203,0,0,20,0,0,0,0,0,0,'','What Kind of Name is Chip, Anyway? - male goblin story'),
    (19,0,25243,0,0,20,0,0,0,0,0,0,'','She Loves Me, She Loves Me NOT! - male goblin story'),
    (19,0,25244,0,0,20,0,1,0,0,0,0,'','What Kind of Name is Candy, Anyway? - female goblin story'),
    (19,0,25251,0,0,8,0,25214,0,0,0,0,'','Final Confrontation - Escape Velocity rewarded'),
    (19,0,25251,0,0,8,0,25243,0,0,0,0,'','Final Confrontation - Candy heart branch rewarded'),
    (19,0,25251,0,1,8,0,25214,0,0,0,0,'','Final Confrontation - Escape Velocity rewarded'),
    (19,0,25251,0,1,8,0,25244,0,0,0,0,'','Final Confrontation - Candy kill branch rewarded');
