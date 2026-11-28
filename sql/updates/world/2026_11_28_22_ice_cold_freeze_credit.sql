-- Move the Cryomatic freeze and death from mutable SmartAI invoker state
-- to the matching spell and Sable Drake scripts.
START TRANSACTION;

SET @ice_cold_old = EXISTS (
    SELECT 1 FROM creature_template WHERE entry=36640 AND AIName='SmartAI' AND ScriptName=''
) AND (
    SELECT COUNT(*) FROM smart_scripts WHERE (entryorguid,source_type,id,link,event_type,event_param1,action_type,action_param1,target_type) IN
        ((36640,0,1,2,8,69230,75,69202,1),(36640,0,2,3,61,0,75,163091,1),(36640,0,3,0,61,0,80,3664000,1),
         (3664000,9,0,0,0,7000,37,0,1),(3664000,9,1,0,0,0,33,36640,7))
)=5 AND (SELECT COUNT(*) FROM smart_scripts WHERE action_type=80 AND action_param1=3664000)=1;

SET @ice_cold_new = EXISTS (
    SELECT 1 FROM creature_template WHERE entry=36640 AND AIName='' AND ScriptName='npc_ice_cold_sable_drake'
) AND EXISTS (
    SELECT 1 FROM spell_script_names WHERE spell_id=69230 AND ScriptName='spell_ice_cold_cryomatic'
) AND NOT EXISTS (
    SELECT 1 FROM smart_scripts WHERE (entryorguid=36640 AND source_type=0 AND id IN(1,2,3)) OR (entryorguid=3664000 AND source_type=9)
);

SET @ice_cold_check = IF((@ice_cold_old OR @ice_cold_new) AND
    EXISTS (SELECT 1 FROM quest_template WHERE ID=14261 AND StartItem=49596) AND
    EXISTS (SELECT 1 FROM quest_objectives WHERE ID=266063 AND QuestID=14261 AND ObjectID=36640 AND Type=0 AND Amount=8) AND
    NOT EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id=69230 AND ScriptName<>'spell_ice_cold_cryomatic') AND
    EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=36640 AND source_type=0 AND id=0 AND link=0 AND action_type=11 AND action_param1=16101),
    'DO 0', 'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''Ice Cold 14261 source differs from verified data''');
PREPARE ice_cold_guard FROM @ice_cold_check;
EXECUTE ice_cold_guard;
DEALLOCATE PREPARE ice_cold_guard;

UPDATE creature_template SET AIName='', ScriptName='npc_ice_cold_sable_drake'
WHERE entry=36640 AND @ice_cold_old;

-- Keep the original ranged attack and remove only the old freeze and credit chain.
DELETE FROM smart_scripts WHERE @ice_cold_old AND (
    (entryorguid=36640 AND source_type=0 AND (id,link) IN((1,2),(2,3),(3,0))) OR
    (entryorguid=3664000 AND source_type=9 AND link=0 AND id IN(0,1))
);
INSERT IGNORE INTO spell_script_names (spell_id, ScriptName) VALUES (69230, 'spell_ice_cold_cryomatic');

COMMIT;
