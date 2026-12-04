-- A personal rack can reopen until both actual warglaives are owned.
START TRANSACTION;
SET @prison_weapons_ready :=
  EXISTS (SELECT 1 FROM gameobject_template WHERE entry=241553 AND type=3 AND Data0=93 AND Data1=241553 AND Data30=60424)
  AND (SELECT COUNT(*) FROM gameobject_loot_template WHERE Entry=241553 AND Item IN(128956,132243)
       AND Reference=0 AND Chance=100 AND MinCount=1 AND MaxCount=1)=2
  AND NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=4 AND SourceGroup=241553
       AND SourceEntry IN(128956,132243) AND NOT (SourceId=0 AND ElseGroup=0 AND
          COALESCE(Comment,'') IN ('Our Last Hope - active weapon quest','Our Last Hope - glaive still missing')));
SET @prison_weapons_guard := IF(@prison_weapons_ready,'DO 0',
  'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''Our Last Hope: the original rack or its loot conditions differ''');
PREPARE prison_weapons_check FROM @prison_weapons_guard;
EXECUTE prison_weapons_check;
DEALLOCATE PREPARE prison_weapons_check;

DELETE FROM conditions WHERE @prison_weapons_ready AND SourceTypeOrReferenceId=4 AND SourceGroup=241553
  AND SourceEntry IN(128956,132243) AND SourceId=0 AND ElseGroup=0 AND
  Comment IN('Our Last Hope - active weapon quest','Our Last Hope - glaive still missing');
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
  ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,Comment)
SELECT 4,241553,Item,0,0,9,0,38669,0,0,0,'Our Last Hope - active weapon quest'
FROM gameobject_loot_template WHERE @prison_weapons_ready AND Entry=241553 AND Item IN(128956,132243)
UNION ALL
SELECT 4,241553,Item,0,0,2,0,Item,1,0,1,'Our Last Hope - glaive still missing'
FROM gameobject_loot_template WHERE @prison_weapons_ready AND Entry=241553 AND Item IN(128956,132243);
COMMIT;
