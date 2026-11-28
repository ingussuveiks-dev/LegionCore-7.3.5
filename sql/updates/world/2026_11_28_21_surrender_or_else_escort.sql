-- Native Surrender or Else! acceptance and the two personal summon actors.
-- Apply with the matching worldserver script registrations.
START TRANSACTION;

SET @surrender_old = EXISTS (
    SELECT 1 FROM smart_scripts WHERE (entryorguid,source_type,id,link,event_type,event_param1,
        action_type,action_param1,action_param2,target_type,target_param1,target_param2) =
        (38432,0,3,0,19,24868,45,1,1,11,38441,20)
) AND (
    SELECT COUNT(*) FROM creature_template WHERE entry IN(38455,38457) AND AIName='SmartAI' AND ScriptName=''
)=2;

SET @surrender_new = EXISTS (
    SELECT 1 FROM smart_scripts WHERE (entryorguid,source_type,id,link,event_type,event_param1,
        action_type,action_param1,action_param2,target_type,target_param1,target_param2) =
        (38432,0,3,0,19,24868,85,72001,2,7,0,0)
) AND (
    SELECT COUNT(*) FROM creature_template
    WHERE AIName='' AND (entry,ScriptName) IN ((38455,'npc_surrender_ace'),(38457,'npc_surrender_hatchling'))
)=2;

SET @surrender_check = IF((@surrender_old OR @surrender_new) AND
    (SELECT COUNT(*) FROM waypoints WHERE entry=38441)=20 AND
    (SELECT COUNT(*) FROM creature_text WHERE CreatureID=38455 AND
        (GroupID,ID,BroadcastTextID) IN ((0,0,38356),(1,0,38357),(2,0,38379),(3,0,38377),(4,0,38381),(5,0,38358)))=6 AND
    NOT EXISTS (SELECT 1 FROM creature_text WHERE CreatureID=38455 AND GroupID IN(6,7)
        AND (GroupID,ID,BroadcastTextID) NOT IN ((6,0,38374),(7,0,38380))),
    'DO 0', 'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''Surrender or Else 24868 source differs from verified data''');
PREPARE surrender_guard FROM @surrender_check;
EXECUTE surrender_guard;
DEALLOCATE PREPARE surrender_guard;

UPDATE smart_scripts
SET action_type=85,action_param1=72001,action_param2=2,target_type=7,target_param1=0,target_param2=0,
    comment='Megs - Accept Surrender or Else - Cast native quest acceptance spell'
WHERE @surrender_old AND (entryorguid,source_type,id,link)=(38432,0,3,0);

UPDATE creature_template
SET AIName='', ScriptName=CASE entry WHEN 38455 THEN 'npc_surrender_ace' ELSE 'npc_surrender_hatchling' END
WHERE @surrender_old AND entry IN(38455,38457);

INSERT IGNORE INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) VALUES
(38455,6,0,'',14,0,100,5,0,0,38374,'Ace - warn the naga on the escorted route'),
(38455,7,0,'',14,0,100,5,0,0,38380,'Ace - ask the naga to keep the path clear');

-- The derived SmartAI still loads its template rows, so retire the two
-- original unscoped opening timers before the controller speaks those lines.
DELETE FROM smart_scripts
WHERE entryorguid=38455 AND source_type=0 AND link=0 AND event_type=60 AND event_flags=1
    AND action_type=1 AND target_type=18 AND target_param1=20 AND
    (id,event_param1,event_param2,action_param1) IN ((0,1000,1000,0),(1,10000,10000,1));

COMMIT;
