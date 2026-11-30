-- Bind the native Nightwatcher action bar to the player's active world quest.
START TRANSACTION;

SET @rally_original =
    EXISTS (SELECT 1 FROM eventobject WHERE guid=400271 AND id=256 AND map=1220 AND areaId=7357)
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=256 AND source_type=13)=1
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=256 AND source_type=13 AND id=0 AND link=0
        AND event_type=89 AND action_type=85 AND action_param1=210554 AND target_type=7)
    AND (SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry=256 AND SourceId=10)=1
    AND EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceGroup=1 AND SourceEntry=256
        AND SourceId=10 AND ElseGroup=0 AND ConditionTypeOrReference=9 AND ConditionTarget=0
        AND ConditionValue1=42108 AND ConditionValue2=0 AND ConditionValue3=0 AND NegativeCondition=0)
    AND EXISTS (SELECT 1 FROM world_quest_update WHERE QuestID=42108 AND AreaID='7357')
    AND NOT EXISTS (SELECT 1 FROM spell_area WHERE spell=210554);

INSERT INTO spell_area
    (spell,area,quest_start,quest_end,aura_spell,racemask,classmask,active_event,gender,autocast,quest_start_status,quest_end_status)
SELECT 210554,7357,42108,0,0,0,0,0,2,1,8,11
WHERE @rally_original;

DELETE FROM smart_scripts
WHERE entryorguid=256 AND source_type=13 AND id=0 AND @rally_original;

DELETE FROM conditions
WHERE SourceTypeOrReferenceId=22 AND SourceGroup=1 AND SourceEntry=256 AND SourceId=10 AND ElseGroup=0
    AND ConditionTypeOrReference=9 AND ConditionTarget=0 AND ConditionValue1=42108 AND @rally_original;

COMMIT;
