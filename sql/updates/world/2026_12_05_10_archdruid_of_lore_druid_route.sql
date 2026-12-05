-- Aranelle offers the alternate Druid introduction after Nature's Call.
INSERT IGNORE INTO creature_queststarter (id,quest) VALUES (94179,44106);

-- Legion player classes 1–12, split by the Druid mask (1024).
UPDATE quest_template_addon
SET AllowableClasses=CASE ID WHEN 44106 THEN 1024 ELSE 3071 END, ExclusiveGroup=38381
WHERE ID IN(38381,44106) AND PrevQuestID=38384 AND AllowableClasses=0 AND ExclusiveGroup=0;

-- Both ordinary follow-ups use either rewarded introduction.
UPDATE quest_template_addon
SET PrevQuestID=0
WHERE ID IN(38225,38235) AND PrevQuestID=38381;

INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES
    (19,0,38225,0,0,8,0,38381,0,0,0,0,'','Solid as a Rock: ordinary introduction rewarded'),
    (19,0,38225,0,1,8,0,44106,0,0,0,0,'','Solid as a Rock: Druid introduction rewarded'),
    (19,0,38235,0,0,8,0,38381,0,0,0,0,'','Death to the Witchmother: ordinary introduction rewarded'),
    (19,0,38235,0,1,8,0,44106,0,0,0,0,'','Death to the Witchmother: Druid introduction rewarded');

-- Retain the native event and collapse only its duplicate rows.
DELETE FROM quest_start_scripts
WHERE id=44106 AND delay=0 AND command=7 AND datalong=44106 AND datalong2=0 AND dataint=0
  AND x=0 AND y=0 AND z=0 AND o=0;
INSERT INTO quest_start_scripts (id,delay,command,datalong,datalong2,dataint,x,y,z,o)
VALUES (44106,0,7,44106,0,0,0,0,0,0);
