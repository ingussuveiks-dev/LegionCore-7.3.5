-- Preserve the two gossip stages and the first choice's native Sashya scene.
START TRANSACTION;

SET @foote_old = EXISTS (SELECT 1 FROM creature_template WHERE entry=34754 AND AIName='SmartAI' AND ScriptName='')
    AND (SELECT COUNT(*) FROM smart_scripts WHERE (entryorguid,source_type,id,link,event_type,event_param1,event_param2,action_type,action_param1,action_param2,target_type) IN
        ((34754,0,0,1,62,10556,0,5,35,0,7),(34754,0,1,2,61,0,0,56,46827,1,7),(34754,0,2,0,61,0,0,37,0,0,1)))=3;
SET @foote_new = EXISTS (SELECT 1 FROM creature_template WHERE entry=34754 AND AIName='SmartAI' AND ScriptName='npc_club_foote')
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=34754 AND source_type=0 AND id=0 AND link=0 AND event_type=62
        AND event_param1=10556 AND event_param2=0 AND action_type=5 AND action_param1=35 AND target_type=7)
    AND NOT EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=34754 AND source_type=0 AND id IN(1,2));

SET @foote_guard = IF((@foote_old OR @foote_new)
    AND EXISTS (SELECT 1 FROM creature WHERE guid=87316 AND id=34754 AND map=1 AND zoneId=17)
    AND EXISTS (SELECT 1 FROM creature WHERE guid=87318 AND id=34651 AND map=1 AND zoneId=17)
    AND EXISTS (SELECT 1 FROM creature_queststarter WHERE id=3391 AND quest=14034)
    AND EXISTS (SELECT 1 FROM creature_questender WHERE id=3391 AND quest=14034)
    AND EXISTS (SELECT 1 FROM quest_objectives WHERE QuestID=14034 AND ID=264764 AND Type=1 AND ObjectID=46827 AND Amount=1)
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=34754 AND source_type=0 AND id=3 AND link=0
        AND event_type=62 AND event_param1=10556 AND event_param2=0 AND action_type=45 AND action_param1=1 AND action_param2=1
        AND target_type=11 AND target_param1=34651 AND target_param2=20)
    AND (SELECT COUNT(*) FROM gossip_menu_option WHERE MenuId=10556 AND OptionID IN(0,1,2) AND OptionNpc=0 AND ActionMenuID=0)=3
    AND (SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=10556 AND ElseGroup=0
        AND (SourceEntry,ConditionTypeOrReference,ConditionTarget,ConditionValue1,NegativeCondition) IN
            ((0,1,1,58951,1),(0,9,0,14034,0),(1,1,1,58951,0),(1,9,0,14034,0),(2,9,0,40880,0)))=5
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry IN(34754,-87316)),
    'DO 0', 'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''Club Foote source differs from verified data''');
PREPARE foote_guard FROM @foote_guard;
EXECUTE foote_guard;
DEALLOCATE PREPARE foote_guard;

UPDATE creature_template SET ScriptName='npc_club_foote' WHERE entry=34754 AND @foote_old;
UPDATE smart_scripts SET link=0 WHERE entryorguid=34754 AND source_type=0 AND id=0 AND @foote_old;
DELETE FROM smart_scripts WHERE entryorguid=34754 AND source_type=0 AND id IN(1,2) AND @foote_old;
COMMIT;
