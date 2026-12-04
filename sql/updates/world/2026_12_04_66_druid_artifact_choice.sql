-- Rensar's 7.3.5 choice uses matching admission at gossip, display and response.
START TRANSACTION;
SET @druid_choice_safe :=
    EXISTS (SELECT 1 FROM gossip_menu_option WHERE MenuID=19156 AND OptionID=0 AND OptionBroadcastTextID=103645)
    AND (SELECT COUNT(*) FROM playerchoice_response WHERE ChoiceId=247) = 4
    AND (SELECT COUNT(*) FROM playerchoice_response WHERE ResponseId IN (529,530,531,545)) = 4
    AND (SELECT COUNT(*) FROM playerchoice_response_reward WHERE ChoiceId=247 AND (
        (ResponseId=529 AND SpellID=200576) OR (ResponseId=530 AND SpellID=199649) OR
        (ResponseId=531 AND SpellID=199650) OR (ResponseId=545 AND SpellID=199651))) = 4
    AND (SELECT COUNT(*) FROM quest_template WHERE ID IN (40646,40781,40701,40702,40703,40838,42430,40647,41689)) = 9
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE
        ((SourceTypeOrReferenceId=15 AND SourceGroup=19156 AND SourceEntry=0) OR
         (SourceTypeOrReferenceId=32 AND SourceEntry=247) OR
         (SourceTypeOrReferenceId=33 AND SourceEntry IN (529,530,531,545)))
        AND NOT (COALESCE(Comment,'') LIKE 'Druid artifact choice - %' AND SourceId=0
            AND SourceGroup=IF(SourceTypeOrReferenceId=15,19156,0))
        AND NOT (SourceTypeOrReferenceId=15 AND SourceGroup=19156 AND SourceEntry=0 AND SourceId=0 AND ElseGroup=0
            AND ConditionTypeOrReference=8 AND ConditionTarget=0 AND ConditionValue1=40646
            AND ConditionValue2=0 AND ConditionValue3=0 AND NegativeCondition=0));
SET @druid_choice_guard := IF(@druid_choice_safe, 'DO 0',
    'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''Druid choice 247: native rows differ or a managed slot is custom''');
PREPARE druid_choice_check FROM @druid_choice_guard;
EXECUTE druid_choice_check;
DEALLOCATE PREPARE druid_choice_check;

DELETE FROM conditions WHERE @druid_choice_safe AND SourceId=0 AND (
    (SourceTypeOrReferenceId=15 AND SourceGroup=19156 AND SourceEntry=0) OR
    (SourceTypeOrReferenceId=32 AND SourceGroup=0 AND SourceEntry=247) OR
    (SourceTypeOrReferenceId=33 AND SourceGroup=0 AND SourceEntry IN (529,530,531,545)));

INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
    ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,Comment)
SELECT scope.SourceType,scope.SourceGroup,scope.SourceEntry,0,stage.Branch,
    CASE predicate.Kind WHEN 0 THEN 15 WHEN 1 THEN 27 WHEN 2 THEN stage.StatusType ELSE 29 END,0,
    CASE predicate.Kind WHEN 0 THEN 1024 WHEN 1 THEN 98 WHEN 2 THEN 40646 ELSE 101195 END,
    CASE predicate.Kind WHEN 1 THEN 3 WHEN 3 THEN 10 ELSE 0 END,0,0,'Druid artifact choice - Rensar and selection quest'
FROM (SELECT 15 AS SourceType,19156 AS SourceGroup,0 AS SourceEntry UNION ALL SELECT 32,0,247) scope
CROSS JOIN (SELECT 0 AS Branch,9 AS StatusType UNION ALL SELECT 1,28 UNION ALL SELECT 2,8) stage
CROSS JOIN (SELECT 0 AS Kind UNION ALL SELECT 1 UNION ALL SELECT 2 UNION ALL SELECT 3) predicate
WHERE @druid_choice_safe AND (scope.SourceType=32 OR predicate.Kind<>3);

-- Keep retrying a selected route possible. A different weapon after the initial
-- turn-in becomes available from level 102 once a real acquisition is rewarded.
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
    ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,Comment)
SELECT 33,0,route.ResponseId,0,stage.Branch,
    CASE predicate.Kind WHEN 0 THEN 8 WHEN 1 THEN 28 WHEN 2 THEN stage.Type ELSE 8 END,0,
    CASE WHEN predicate.Kind<2 THEN route.Finale WHEN predicate.Kind=3 THEN stage.Value
        WHEN stage.Branch=2 THEN route.Chosen WHEN stage.Branch>2 THEN 102 ELSE 40646 END,
    IF(predicate.Kind=2 AND stage.Branch>2,3,0),0,IF(predicate.Kind<2,1,0),'Druid artifact choice - unfinished route and selection stage'
FROM (SELECT 529 AS ResponseId,40781 AS Chosen,40838 AS Finale UNION ALL SELECT 530,40701,42430
    UNION ALL SELECT 531,40702,40647 UNION ALL SELECT 545,40703,41689) route
CROSS JOIN (SELECT 0 AS Branch,9 AS Type,0 AS Value UNION ALL SELECT 1,28,0 UNION ALL SELECT 2,8,0
    UNION ALL SELECT 3,27,40838 UNION ALL SELECT 4,27,42430 UNION ALL SELECT 5,27,40647 UNION ALL SELECT 6,27,41689) stage
CROSS JOIN (SELECT 0 AS Kind UNION ALL SELECT 1 UNION ALL SELECT 2 UNION ALL SELECT 3) predicate
WHERE @druid_choice_safe AND stage.Value<>route.Finale AND (predicate.Kind<3 OR stage.Branch>2);
COMMIT;
