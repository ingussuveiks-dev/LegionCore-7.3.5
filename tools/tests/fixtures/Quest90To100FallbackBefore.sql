SET SESSION group_concat_max_len=1048576;
CREATE TEMPORARY TABLE quest_template AS SELECT * FROM legion_world.quest_template;
ALTER TABLE quest_template ADD PRIMARY KEY (ID);
CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives;
ALTER TABLE quest_objectives ADD PRIMARY KEY (ID);

CREATE TEMPORARY TABLE expected_fallback AS
SELECT q.ID
FROM quest_template q
JOIN quest_template_locale l ON l.ID=q.ID AND l.locale='enUS'
LEFT JOIN disables d ON d.sourceType=1 AND d.entry=q.ID
WHERE q.MinLevel BETWEEN 90 AND 100 AND COALESCE(q.LogTitle,'')='' AND l.LogTitle<>''
  AND (q.Flags & 17408)=0 AND d.entry IS NULL
  AND (q.StartItem<>0 OR EXISTS (SELECT 1 FROM creature_queststarter s WHERE s.quest=q.ID)
       OR EXISTS (SELECT 1 FROM gameobject_queststarter s WHERE s.quest=q.ID));
ALTER TABLE expected_fallback ADD PRIMARY KEY (ID);

CREATE TEMPORARY TABLE quest_text_before AS
SELECT ID,LogTitle,LogDescription,QuestDescription,AreaDescription,PortraitGiverText,PortraitGiverName,
       PortraitTurnInText,PortraitTurnInName,QuestCompletionLog
FROM quest_template;
ALTER TABLE quest_text_before ADD PRIMARY KEY (ID);

CREATE TEMPORARY TABLE objective_before AS
SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged
FROM quest_objectives;
ALTER TABLE objective_before ADD PRIMARY KEY (ID);

SELECT GROUP_CONCAT(CONCAT('IFNULL(HEX(`',COLUMN_NAME,'`),''NULL'')') ORDER BY ORDINAL_POSITION SEPARATOR ',')
INTO @mechanics_columns
FROM information_schema.COLUMNS
WHERE TABLE_SCHEMA='legion_world' AND TABLE_NAME='quest_template'
  AND COLUMN_NAME NOT IN('LogTitle','LogDescription','QuestDescription','AreaDescription','PortraitGiverText',
                         'PortraitGiverName','PortraitTurnInText','PortraitTurnInName','QuestCompletionLog');
SET @mechanics_hash=CONCAT('SHA2(CONCAT_WS(''|'',',@mechanics_columns,'),256)');
SET @baseline_sql=CONCAT('CREATE TEMPORARY TABLE mechanics_before AS SELECT ID, ',@mechanics_hash,' AS digest FROM quest_template');
PREPARE query FROM @baseline_sql;
EXECUTE query;
DEALLOCATE PREPARE query;
ALTER TABLE mechanics_before ADD PRIMARY KEY (ID);

SELECT 'expected_titles', COUNT(*) FROM expected_fallback;
