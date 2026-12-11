-- Use the existing Altar at spawn 139722, beside the native ritual summon destinations.
-- The existing source-17 condition still requires active quest 34092.
UPDATE gameobject_template SET type=10, Data1=34092, Data3=1000, Data10=156087, Data16=1, Data20=1, Data23=1, Data26=1 WHERE entry=227550 AND type=5;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(17,0,156087,0,0,2,0,109163,1,0,0,0,'','Ritual of the Ango-rosh requires the first book'),
(17,0,156087,0,0,2,0,109162,1,0,0,0,'','Ritual of the Ango-rosh requires the second book'),
(17,0,156087,0,0,41,0,34092,77386,1,1,0,'','Ritual of the Ango-rosh requires an unfinished ritual objective'),
(17,0,156087,0,0,1,0,156087,0,0,1,0,'','Ritual of the Ango-rosh cannot be started a second time during the channel');
