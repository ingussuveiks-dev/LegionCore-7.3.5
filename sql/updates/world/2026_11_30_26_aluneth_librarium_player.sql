-- The Mage Librarium arrival is a one-shot event. A friendly NPC can enter
-- LOS first and consume it while starting the LINK without player credit.
START TRANSACTION;

SET @aluneth_librarium_original =
    EXISTS (SELECT 1 FROM creature WHERE guid=370555 AND id=45396 AND map=1583 AND PhaseId='6068')
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=45396 AND source_type=0
        AND id=0 AND link=1 AND event_type=10 AND event_flags=1 AND event_param1=1 AND event_param2=30
        AND action_type=205 AND action_param1=92 AND action_param2=49863 AND target_type=7)
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=45396 AND source_type=0
        AND id=1 AND event_type=61 AND action_type=45 AND action_param1=1 AND action_param2=1
        AND target_type=19 AND target_param1=106747 AND target_param2=70)
    AND (SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=22
        AND SourceGroup=1 AND SourceEntry=45396 AND SourceId=0)=2
    AND EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=22
        AND SourceGroup=1 AND SourceEntry=45396 AND SourceId=0 AND ElseGroup=0
        AND ConditionTypeOrReference=44 AND ConditionTarget=1 AND ConditionValue1=1101
        AND ConditionValue2=1 AND ConditionValue3=0 AND NegativeCondition=0)
    AND EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=22
        AND SourceGroup=1 AND SourceEntry=45396 AND SourceId=0 AND ElseGroup=0
        AND ConditionTypeOrReference=29 AND ConditionTarget=1 AND ConditionValue1=106747
        AND ConditionValue2=70 AND ConditionValue3=0 AND NegativeCondition=0);

INSERT INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
     ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
SELECT 22,1,45396,0,0,31,0,4,0,0,0,0,'','The Mage Librarium arrival invoker must be a player'
WHERE @aluneth_librarium_original
UNION ALL
SELECT 22,1,45396,0,0,15,0,128,0,0,0,0,'','The Mage Librarium arrival invoker must be a Mage'
WHERE @aluneth_librarium_original
UNION ALL
SELECT 22,1,45396,0,0,36,0,0,0,0,0,0,'','The Mage Librarium arrival invoker must be alive'
WHERE @aluneth_librarium_original
UNION ALL
SELECT 22,1,45396,0,0,9,0,42011,0,0,0,0,'','The Mage Librarium arrival invoker has the active Nexus Vault quest'
WHERE @aluneth_librarium_original;

COMMIT;
