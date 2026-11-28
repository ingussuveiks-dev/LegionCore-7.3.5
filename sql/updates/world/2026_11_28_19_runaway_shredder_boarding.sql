-- Deploy with the worldserver that checks real driver boarding for quest 14129.
START TRANSACTION;

SET @shredder_original = (
    SELECT COUNT(*)=5
    FROM smart_scripts
    WHERE source_type=0 AND (
        (entryorguid,id,link,event_type,action_type,action_param1,target_type) IN
        ((35111,3,7,61,41,30000,1),(35111,4,5,73,85,66778,7),
         (35111,5,0,61,41,1000,1),(35111,7,0,61,33,35111,7),(35129,0,0,60,41,0,1))
    )
) AND NOT EXISTS (
    SELECT 1 FROM smart_scripts WHERE entryorguid=35111 AND source_type=0 AND
        ((id=3 AND link=0) OR (link IN(4,5,7) AND (id,link) NOT IN ((3,7),(4,5))))
) AND EXISTS (
    SELECT 1 FROM smart_scripts WHERE entryorguid=35129 AND source_type=0 AND id=0 AND link=0
        AND event_param1=5000 AND event_param2=5000 AND event_param3=0 AND event_param4=0
);
SET @shredder_repaired = EXISTS (
    SELECT 1 FROM smart_scripts WHERE entryorguid=35111 AND source_type=0 AND id=3 AND link=0
        AND event_type=61 AND action_type=41 AND action_param1=30000 AND target_type=1
) AND NOT EXISTS (
    SELECT 1 FROM smart_scripts WHERE source_type=0 AND
        ((entryorguid=35111 AND id IN (4,5,7)) OR (entryorguid=35129 AND id=0))
);
SET @shredder_check = IF((@shredder_original OR @shredder_repaired) AND
    EXISTS (SELECT 1 FROM npc_spellclick_spells WHERE npc_entry=35111 AND spell_id=66778 AND cast_flags=1) AND
    EXISTS (SELECT 1 FROM npc_spellclick_spells WHERE npc_entry=35129 AND spell_id=46598 AND cast_flags=1) AND
    EXISTS (SELECT 1 FROM creature_template WHERE entry=35129 AND VehicleId=460 AND AIName='SmartAI') AND
    EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=35111 AND source_type=0 AND id=6 AND link=0
        AND event_type=11 AND action_type=42 AND target_type=1 AND (action_param1,action_param2) IN ((0,1),(1,0))),
    'DO 0', 'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''Runaway Shredder data differs from verified source''');
PREPARE shredder_guard FROM @shredder_check;
EXECUTE shredder_guard;
DEALLOCATE PREPARE shredder_guard;

-- Keep the surrender and original 30s cleanup. The native Reprogramming click
-- and successful driver join now own source consumption and capture credit.
UPDATE smart_scripts SET link=0
WHERE @shredder_original AND (entryorguid,source_type,id,link)=(35111,0,3,7);
DELETE FROM smart_scripts WHERE @shredder_original AND
    (entryorguid,source_type,id,link) IN ((35111,0,4,5),(35111,0,5,0),(35111,0,7,0),(35129,0,0,0));

-- Floor at one health even when a low-level creature's rounded 1% is zero.
UPDATE smart_scripts SET action_param1=1, action_param2=0, comment='On Spawn - Set Invincibility Floor to One Health'
WHERE (entryorguid,source_type,id,link,event_type,action_type,action_param1,action_param2,target_type)=(35111,0,6,0,11,42,0,1,1);

COMMIT;
