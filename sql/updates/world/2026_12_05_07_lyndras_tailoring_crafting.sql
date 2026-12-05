-- Restore the two native crafts and their supply from Lyndras' Azsuna workshop.
START TRANSACTION;
SET @lyndras_ready := EXISTS (SELECT 1 FROM quest_template WHERE ID=38949 AND RewardSpell=186018)
    AND EXISTS (SELECT 1 FROM quest_template_addon WHERE ID=38949 AND PrevQuestID=38947 AND RequiredSkillID=197)
    AND EXISTS (SELECT 1 FROM creature_queststarter WHERE id=93967 AND quest=38949)
    AND EXISTS (SELECT 1 FROM creature_questender WHERE id=93967 AND quest=38949)
    AND EXISTS (SELECT 1 FROM quest_objectives WHERE ID=278891 AND QuestID=38949 AND Type=1 AND ObjectID=127344 AND Amount=1 AND StorageIndex=0)
    AND EXISTS (SELECT 1 FROM quest_objectives WHERE ID=278892 AND QuestID=38949 AND Type=1 AND ObjectID=127345 AND Amount=1 AND StorageIndex=1)
    AND EXISTS (SELECT 1 FROM gameobject WHERE guid=108799 AND id=242658 AND map=1220 AND zoneId=7334)
    AND EXISTS (SELECT 1 FROM gameobject WHERE guid=108800 AND id=242657 AND map=1220 AND zoneId=7334)
    AND EXISTS (SELECT 1 FROM gameobject_loot_template WHERE Entry=242657 AND Item=127343 AND QuestRequired=1 AND MinCount=2 AND MaxCount=2)
    AND NOT EXISTS (SELECT 1 FROM quest_objectives WHERE ID=293797 AND NOT (QuestID=38949 AND Type=1 AND ObjectID=127343 AND StorageIndex=2))
    AND NOT EXISTS (SELECT 1 FROM quest_objectives WHERE QuestID=38949 AND StorageIndex=2 AND ID<>293797)
    AND NOT EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id=186018 AND ScriptName<>'spell_lyndras_reward_recipes')
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=19 AND SourceGroup=0 AND SourceEntry=38949
        AND NOT (ElseGroup=0 AND ConditionTypeOrReference=8 AND ConditionValue1=38948 AND NegativeCondition=0));

DELETE FROM smart_scripts
WHERE @lyndras_ready AND entryorguid=93967 AND source_type=0 AND link=0 AND event_type=19 AND event_param1=38949
    AND action_type=56 AND action_param2=1 AND target_type=7
    AND ((id=3 AND action_param1=127344) OR (id=4 AND action_param1=127345));

INSERT INTO quest_objectives (ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,VerifiedBuild,Bugged)
SELECT 293797,38949,1,2,127343,2,4,0,0,'Collect Lyndras'' Runic Catgut',0,0
WHERE @lyndras_ready AND NOT EXISTS (SELECT 1 FROM quest_objectives WHERE ID=293797);

INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
    ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
SELECT 19,0,38949,0,0,8,0,38948,0,0,0,0,'','So You Think You Can Sew also requires Runic Catgut'
WHERE @lyndras_ready AND NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=19 AND SourceGroup=0 AND SourceEntry=38949
    AND ElseGroup=0 AND ConditionTypeOrReference=8 AND ConditionValue1=38948 AND NegativeCondition=0);

INSERT INTO spell_script_names (spell_id,ScriptName)
SELECT 186018,'spell_lyndras_reward_recipes'
WHERE @lyndras_ready AND NOT EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id=186018 AND ScriptName='spell_lyndras_reward_recipes');

COMMIT;
