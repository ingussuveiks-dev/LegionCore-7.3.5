SELECT 'titles_recovered', COUNT(*) FROM expected_fallback e JOIN quest_template q ON q.ID=e.ID WHERE q.LogTitle<>'';
SELECT 'titles_wrong', COUNT(*) FROM expected_fallback e JOIN quest_template q ON q.ID=e.ID
JOIN quest_template_locale l ON l.ID=e.ID AND l.locale='enUS' WHERE NOT (BINARY q.LogTitle <=> BINARY l.LogTitle);

SELECT 'locale_text_mismatches', COUNT(*) FROM expected_fallback e JOIN quest_template q ON q.ID=e.ID
JOIN quest_text_before b ON b.ID=q.ID JOIN quest_template_locale l ON l.ID=e.ID AND l.locale='enUS'
WHERE NOT (BINARY q.LogDescription <=> BINARY COALESCE(NULLIF(b.LogDescription,''),NULLIF(l.LogDescription,''),b.LogDescription))
   OR NOT (BINARY q.QuestDescription <=> BINARY COALESCE(NULLIF(b.QuestDescription,''),NULLIF(l.QuestDescription,''),b.QuestDescription))
   OR NOT (BINARY q.AreaDescription <=> BINARY COALESCE(NULLIF(b.AreaDescription,''),NULLIF(l.AreaDescription,''),b.AreaDescription))
   OR NOT (BINARY q.PortraitGiverText <=> BINARY COALESCE(NULLIF(b.PortraitGiverText,''),NULLIF(l.PortraitGiverText,''),b.PortraitGiverText))
   OR NOT (BINARY q.PortraitGiverName <=> BINARY COALESCE(NULLIF(b.PortraitGiverName,''),NULLIF(l.PortraitGiverName,''),b.PortraitGiverName))
   OR NOT (BINARY q.PortraitTurnInText <=> BINARY COALESCE(NULLIF(b.PortraitTurnInText,''),NULLIF(l.PortraitTurnInText,''),b.PortraitTurnInText))
   OR NOT (BINARY q.PortraitTurnInName <=> BINARY COALESCE(NULLIF(b.PortraitTurnInName,''),NULLIF(l.PortraitTurnInName,''),b.PortraitTurnInName))
   OR NOT (BINARY q.QuestCompletionLog <=> BINARY COALESCE(NULLIF(b.QuestCompletionLog,''),NULLIF(l.QuestCompletionLog,''),b.QuestCompletionLog));

SELECT 'out_of_scope_title_or_text_changes', COUNT(*) FROM quest_template q
JOIN quest_text_before b ON b.ID=q.ID LEFT JOIN expected_fallback e ON e.ID=q.ID WHERE e.ID IS NULL
AND (NOT (BINARY q.LogTitle <=> BINARY b.LogTitle) OR NOT (BINARY q.LogDescription <=> BINARY b.LogDescription)
  OR NOT (BINARY q.QuestDescription <=> BINARY b.QuestDescription) OR NOT (BINARY q.AreaDescription <=> BINARY b.AreaDescription)
  OR NOT (BINARY q.PortraitGiverText <=> BINARY b.PortraitGiverText) OR NOT (BINARY q.PortraitGiverName <=> BINARY b.PortraitGiverName)
  OR NOT (BINARY q.PortraitTurnInText <=> BINARY b.PortraitTurnInText) OR NOT (BINARY q.PortraitTurnInName <=> BINARY b.PortraitTurnInName)
  OR NOT (BINARY q.QuestCompletionLog <=> BINARY b.QuestCompletionLog));

SELECT 'objectives_restored', COUNT(*) FROM quest_objectives o JOIN objective_before b ON b.ID=o.ID
WHERE NOT (BINARY o.Description <=> BINARY b.Description);

SELECT 'objective_changes_outside_scope', COUNT(*) FROM quest_objectives o JOIN objective_before b ON b.ID=o.ID
LEFT JOIN expected_fallback e ON e.ID=o.QuestID LEFT JOIN quest_objectives_locale l ON l.ID=o.ID
  AND l.QuestID=o.QuestID AND l.StorageIndex=o.StorageIndex AND l.locale='enUS'
WHERE (e.ID IS NULL OR COALESCE(b.Description,'')<>'' OR COALESCE(l.Description,'')='')
  AND NOT (BINARY o.Description <=> BINARY b.Description);

SELECT 'objective_gameplay_changes', COUNT(*) FROM quest_objectives o JOIN objective_before b ON b.ID=o.ID
WHERE NOT ((o.QuestID <=> b.QuestID) AND (o.Type <=> b.Type) AND (o.StorageIndex <=> b.StorageIndex)
    AND (o.ObjectID <=> b.ObjectID) AND (o.Amount <=> b.Amount) AND (o.Flags <=> b.Flags)
    AND (o.Flags2 <=> b.Flags2) AND (o.TaskStep <=> b.TaskStep) AND (o.Bugged <=> b.Bugged));

SET @compare_sql=CONCAT('SELECT ''quest_gameplay_changes'', COUNT(*) FROM (SELECT ID, ',@mechanics_hash,
  ' AS digest FROM quest_template) q JOIN mechanics_before b ON b.ID=q.ID WHERE q.digest<>b.digest');
PREPARE compare FROM @compare_sql;
EXECUTE compare;
DEALLOCATE PREPARE compare;

SELECT 'removed_or_added_rows', ABS((SELECT COUNT(*) FROM quest_template)-(SELECT COUNT(*) FROM quest_text_before))
  + ABS((SELECT COUNT(*) FROM quest_objectives)-(SELECT COUNT(*) FROM objective_before));
