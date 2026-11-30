-- Earlier World24 files could leave the SmartAI actions installed and report
-- the migration as released after rejecting its conditions insert.
START TRANSACTION;

SET @aluneth_guide_conditions_missing =
    EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=106747 AND source_type=0
        AND id=3 AND link=0 AND event_type=61 AND event_flags=1 AND action_type=22 AND action_param1=1
        AND target_type=1 AND target_param1=0 AND comment='Azuregos - Arm the player follow after opening the Mage gate')
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=106747 AND source_type=0
        AND id=27 AND link=0 AND event_type=10 AND event_phase_mask=1 AND event_chance=100 AND event_flags=257
        AND event_param1=1 AND event_param2=100 AND action_type=29 AND target_type=7
        AND comment='Azuregos - Follow the eligible Mage when in sight after the gate')
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=45396 AND source_type=0
        AND id=0 AND link=1 AND event_type=10 AND action_type=205 AND action_param1=92 AND action_param2=49863)
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=45396 AND source_type=0
        AND id=1 AND event_type=61 AND action_type=45 AND action_param1=1 AND action_param2=1
        AND target_type=19 AND target_param1=106747 AND target_param2=70)
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry=106747 AND SourceId=0 AND SourceGroup=28)
    AND (SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceGroup=1 AND SourceEntry=45396 AND SourceId=0)=1
    AND EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceGroup=1 AND SourceEntry=45396 AND SourceId=0
        AND ElseGroup=0 AND ConditionTypeOrReference=44 AND ConditionTarget=1 AND ConditionValue1=1101 AND ConditionValue2=1 AND NegativeCondition=0);

INSERT INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
SELECT 22,28,106747,0,0,9,0,42011,0,0,0,0,'','Azuregos follows a player with the active Nexus Vault quest'
WHERE @aluneth_guide_conditions_missing
UNION ALL
SELECT 22,28,106747,0,0,44,1,1101,1,0,0,0,'','Azuregos waits during Seeking Answers in the Mage scenario'
WHERE @aluneth_guide_conditions_missing
UNION ALL
SELECT 22,1,45396,0,0,29,1,106747,70,0,0,0,'','Librarium requires the Mage Azuregos receiver in native DATA range'
WHERE @aluneth_guide_conditions_missing;

COMMIT;
