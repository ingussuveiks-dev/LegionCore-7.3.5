-- Assistant Greely replaces a missing Fireliminator during either Secret Lab quest.
INSERT IGNORE INTO gossip_menu_option (MenuID,OptionID,OptionNpc,OptionText,OptionBroadcastTextID,VerifiedBuild)
VALUES (10797,1,0,'',50759,0);

INSERT IGNORE INTO smart_scripts
    (entryorguid,source_type,id,link,event_type,event_chance,event_param1,event_param2,
     action_type,action_param1,action_param2,target_type,comment)
VALUES
    (36077,0,3,4,62,100,10797,1,56,49132,1,7,'Assistant Greely - Replace the missing Fireliminator'),
    (36077,0,4,5,61,100,0,0,1,1,0,7,'Assistant Greely - Respond after handing over the tool'),
    (36077,0,5,0,61,100,0,0,72,0,0,7,'Assistant Greely - Close the replacement dialogue');

INSERT IGNORE INTO creature_text
    (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment)
VALUES (36077,1,0,'',15,0,100,0,0,0,50760,'Assistant Greely - Fireliminator replacement');

-- Check the quest and the bags/bank both while opening the menu and when selecting the option.
INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
     ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
SELECT src.SourceType,src.SourceGroup,src.SourceEntry,0,eligibility.WhichQuest,eligibility.ConditionType,
       0,eligibility.Value1,eligibility.Value2,eligibility.Value3,eligibility.Negative,0,'','Greely Fireliminator replacement'
FROM (
    SELECT 15 AS SourceType,10797 AS SourceGroup,1 AS SourceEntry
    UNION ALL SELECT 22,4,36077
) AS src
CROSS JOIN (
    SELECT 0 AS WhichQuest,9 AS ConditionType,14308 AS Value1,0 AS Value2,0 AS Value3,0 AS Negative
    UNION ALL SELECT 0,2,49132,1,1,1
    UNION ALL SELECT 0,36,0,0,0,0
    UNION ALL SELECT 1,9,14310,0,0,0
    UNION ALL SELECT 1,2,49132,1,1,1
    UNION ALL SELECT 1,36,0,0,0,0
) AS eligibility;

-- Only present the handoff reply if AddItem actually stored the tool.
INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
     ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES (22,5,36077,0,0,2,0,49132,1,0,0,0,'','Greely replacement is in carried inventory');
