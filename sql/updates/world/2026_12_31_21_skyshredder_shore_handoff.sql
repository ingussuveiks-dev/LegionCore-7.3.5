START TRANSACTION;

UPDATE creature_template
SET ScriptName = 'npc_skyshredder_patch'
WHERE entry = 49378 AND AIName = '' AND ScriptName = ''
    AND EXISTS (SELECT 1 FROM creature WHERE guid = 153905 AND id = 49378 AND map = 765)
    AND EXISTS (SELECT 1 FROM creature WHERE guid = 153906 AND id = 49000 AND map = 0);

UPDATE quest_template_addon SET PrevQuestID = 28591
WHERE ID IN (28592, 28593, 28594) AND PrevQuestID = 0;

COMMIT;
