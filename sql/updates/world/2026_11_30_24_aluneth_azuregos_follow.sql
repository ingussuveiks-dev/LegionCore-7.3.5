-- Mage 42011, scenario 1101. Keep Azuregos's original first waypoint, speech
-- and door. Wait for the actual eligible Mage after the gate instead of using
-- a one-shot nearest-player search at the instant the waypoint is reached.
START TRANSACTION;

SET @aluneth_guide_original =
    EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=106747 AND source_type=0
        AND id=1 AND link=2 AND event_type=40 AND event_param1=1 AND event_param2=106747 AND action_type=206 AND action_param1=2143)
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=106747 AND source_type=0
        AND id=2 AND link=3 AND event_type=61 AND action_type=9 AND target_type=15 AND target_param1=248515 AND target_param2=30)
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=106747 AND source_type=0
        AND id=3 AND link=0 AND event_type=61 AND event_flags=1 AND action_type=29 AND
        action_param1=0 AND action_param2=0 AND action_param3=0 AND action_param4=0 AND action_param5=0 AND
        target_type=21 AND target_param1=100)
    AND NOT EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=106747 AND source_type=0 AND (id=27 OR event_phase_mask<>0 OR action_type=22))
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry=106747 AND SourceId=0 AND SourceGroup IN(4,28))
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=45396 AND source_type=0
        AND id=0 AND link=1 AND event_type=10 AND action_type=205 AND action_param1=92 AND action_param2=49863)
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=45396 AND source_type=0
        AND id=1 AND event_type=61 AND action_type=45 AND action_param1=1 AND action_param2=1
        AND target_type=19 AND target_param1=106747 AND target_param2=70)
    AND (SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceGroup=1 AND SourceEntry=45396 AND SourceId=0)=1
    AND EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceGroup=1 AND SourceEntry=45396 AND SourceId=0
        AND ElseGroup=0 AND ConditionTypeOrReference=44 AND ConditionTarget=1 AND ConditionValue1=1101 AND ConditionValue2=1 AND NegativeCondition=0);

UPDATE smart_scripts
SET action_type=22, action_param1=1, target_type=1, target_param1=0,
    comment='Azuregos - Arm the player follow after opening the Mage gate'
WHERE entryorguid=106747 AND source_type=0 AND id=3 AND link=0 AND @aluneth_guide_original;

INSERT INTO smart_scripts
    (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,
     action_type,target_type,comment)
SELECT 106747,0,27,0,10,1,100,257,1,100,29,7,
       'Azuregos - Follow the eligible Mage when in sight after the gate'
WHERE @aluneth_guide_original;

-- The Librarium trigger and the native DATA receiver must both be present
-- before consuming the one-shot Reach the Librarium transition.
INSERT INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorType,ErrorTextId,ScriptName,Comment)
SELECT 22,28,106747,0,0,9,0,42011,0,0,0,0,0,'','Azuregos follows a player with the active Nexus Vault quest'
WHERE @aluneth_guide_original
UNION ALL
SELECT 22,28,106747,0,0,44,1,1101,1,0,0,0,0,'','Azuregos waits during Seeking Answers in the Mage scenario'
WHERE @aluneth_guide_original
UNION ALL
SELECT 22,1,45396,0,0,29,1,106747,70,0,0,0,0,'','Librarium requires the Mage Azuregos receiver in native DATA range'
WHERE @aluneth_guide_original;

COMMIT;
