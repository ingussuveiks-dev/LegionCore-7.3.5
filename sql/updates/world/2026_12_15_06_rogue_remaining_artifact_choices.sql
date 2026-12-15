-- Requires the worldserver choice 262 display and response condition checks.
START TRANSACTION;

SET @rogue_choice_safe :=
    EXISTS (SELECT 1 FROM playerchoice WHERE ChoiceId = 262)
    AND (SELECT COUNT(*) FROM playerchoice_response WHERE ChoiceId = 262) = 3
    AND (SELECT COUNT(*) FROM playerchoice_response r
         JOIN playerchoice_response_reward w ON w.ChoiceId = r.ChoiceId AND w.ResponseId = r.ResponseId
         WHERE r.ChoiceId = 262 AND ((r.ResponseId = 568 AND w.SpellID = 201345)
             OR (r.ResponseId = 569 AND w.SpellID = 201346) OR (r.ResponseId = 570 AND w.SpellID = 201347))) = 3
    AND (SELECT COUNT(*) FROM quest_template WHERE ID IN (40840,40849,41924,42504,42627)) = 5
    AND NOT EXISTS (
        SELECT 1 FROM conditions WHERE ((SourceTypeOrReferenceId = 32 AND SourceEntry = 262)
            OR (SourceTypeOrReferenceId = 33 AND SourceEntry IN (568,569,570)))
            AND NOT (SourceGroup = 0 AND SourceId = 0 AND COALESCE(Comment,'') LIKE 'Rogue remaining artifact choice - %')
    );
SET @rogue_choice_guard := IF(@rogue_choice_safe, 'DO 0',
    'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''Rogue choice 262: native routes differ or target conditions are custom''');
PREPARE rogue_choice_check FROM @rogue_choice_guard;
EXECUTE rogue_choice_check;
DEALLOCATE PREPARE rogue_choice_check;

DELETE FROM conditions WHERE SourceGroup = 0 AND SourceId = 0
    AND ((SourceTypeOrReferenceId = 32 AND SourceEntry = 262)
      OR (SourceTypeOrReferenceId = 33 AND SourceEntry IN (568,569,570)))
    AND Comment LIKE 'Rogue remaining artifact choice - %';

INSERT INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
     ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,Comment)
VALUES
    (32,0,262,0,0,15,0,8,0,0,0,'Rogue remaining artifact choice - Rogue'),
    (32,0,262,0,0,9,0,40840,0,0,0,'Rogue remaining artifact choice - initial selection quest active'),
    (32,0,262,0,1,15,0,8,0,0,0,'Rogue remaining artifact choice - Rogue'),
    (32,0,262,0,1,28,0,40840,0,0,0,'Rogue remaining artifact choice - initial selection quest complete'),
    (32,0,262,0,2,15,0,8,0,0,0,'Rogue remaining artifact choice - Rogue'),
    (32,0,262,0,2,8,0,40840,0,0,0,'Rogue remaining artifact choice - initial selection quest rewarded'),
    (33,0,568,0,0,8,0,42504,0,0,1,'Rogue remaining artifact choice - Kingslayers alternate acquisition not rewarded'),
    (33,0,568,0,0,28,0,42504,0,0,1,'Rogue remaining artifact choice - Kingslayers alternate acquisition not awaiting turn-in'),
    (33,0,568,0,0,8,0,42627,0,0,1,'Rogue remaining artifact choice - Kingslayers acquisition not rewarded'),
    (33,0,568,0,0,28,0,42627,0,0,1,'Rogue remaining artifact choice - Kingslayers acquisition not awaiting turn-in'),
    (33,0,569,0,0,8,0,40849,0,0,1,'Rogue remaining artifact choice - Dreadblades acquisition not rewarded'),
    (33,0,569,0,0,28,0,40849,0,0,1,'Rogue remaining artifact choice - Dreadblades acquisition not awaiting turn-in'),
    (33,0,570,0,0,8,0,41924,0,0,1,'Rogue remaining artifact choice - Fangs acquisition not rewarded'),
    (33,0,570,0,0,28,0,41924,0,0,1,'Rogue remaining artifact choice - Fangs acquisition not awaiting turn-in');

COMMIT;
