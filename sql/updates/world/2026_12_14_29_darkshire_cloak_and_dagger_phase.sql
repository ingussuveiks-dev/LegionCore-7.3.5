-- Darkshire's original altar, runes and quest actors are already placed in 6598.
START TRANSACTION;

INSERT IGNORE INTO phase_definitions
(zoneId,entry,phasemask,phaseId,PreloadMapID,VisibleMapID,UiWorldMapAreaID,flags,comment)
VALUES (10,11,0,'6598',0,0,0,16,'Darkshire - Cloak and Dagger');

INSERT IGNORE INTO conditions
(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
 ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES
(23,10,11,0,0,9,0,42539,0,0,0,0,'','Cloak and Dagger is active'),
(23,10,11,0,0,15,0,8,0,0,0,0,'','Cloak and Dagger requires a rogue'),
(23,10,11,0,0,23,0,42,0,0,0,0,'','Cloak and Dagger is in Darkshire'),
(23,10,11,0,1,28,0,42539,0,0,0,0,'','Cloak and Dagger is complete and unclaimed'),
(23,10,11,0,1,15,0,8,0,0,0,0,'','Cloak and Dagger requires a rogue'),
(23,10,11,0,1,23,0,42,0,0,0,0,'','Cloak and Dagger is in Darkshire');

COMMIT;
