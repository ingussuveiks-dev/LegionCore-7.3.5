-- The optional raid quest follows the completed legendary ring ceremony of the player's faction.
INSERT IGNORE INTO creature_queststarter (id,quest) VALUES (92213,39004);

DELETE FROM conditions WHERE SourceTypeOrReferenceId=19 AND SourceGroup=0 AND SourceEntry=39004 AND SourceId=0;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ScriptName,Comment) VALUES
(19,0,39004,0,0,6,0,469,0,0,0,'','Darkness Incarnate: Alliance faction'),
(19,0,39004,0,0,8,0,37839,0,0,0,'','Darkness Incarnate: Light Be With You rewarded'),
(19,0,39004,0,1,6,0,67,0,0,0,'','Darkness Incarnate: Horde faction'),
(19,0,39004,0,1,8,0,37840,0,0,0,'','Darkness Incarnate: Draenor''s Blessing rewarded');

UPDATE quest_template q
JOIN quest_template_locale l ON l.ID=q.ID AND l.locale='enUS'
SET q.LogTitle=COALESCE(q.LogTitle,l.LogTitle),
    q.LogDescription=COALESCE(q.LogDescription,l.LogDescription),
    q.QuestDescription=COALESCE(q.QuestDescription,l.QuestDescription)
WHERE q.ID=39004 AND l.LogTitle<>'';
