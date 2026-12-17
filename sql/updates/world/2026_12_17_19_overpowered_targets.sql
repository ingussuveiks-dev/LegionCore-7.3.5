-- Overpowered targets mana devices. Perimeter wards belong to a different objective.
UPDATE conditions SET ConditionValue2=216299,
    Comment='Kirin Tor Mana Crystal - Sunreaver Mana Collector'
WHERE SourceTypeOrReferenceId=13 AND SourceGroup=1 AND SourceEntry=139603 AND SourceId=0
    AND ElseGroup=0 AND ConditionTypeOrReference=31 AND ConditionTarget=0
    AND ConditionValue1=5 AND ConditionValue2=217758 AND ConditionValue3=0 AND NegativeCondition=0;

UPDATE conditions SET ConditionValue2=216316,
    Comment='Sunreaver Mana Crystal - Kirin Tor Mana Focus'
WHERE SourceTypeOrReferenceId=13 AND SourceGroup=1 AND SourceEntry=139736 AND SourceId=0
    AND ElseGroup=0 AND ConditionTypeOrReference=31 AND ConditionTarget=0
    AND ConditionValue1=5 AND ConditionValue2=217169 AND ConditionValue3=0 AND NegativeCondition=0;
