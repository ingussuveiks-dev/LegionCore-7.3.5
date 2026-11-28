-- Bind the existing Huldar to the two-wave defense. Retain his two arrival quests.
START TRANSACTION;

SET @shipment_old = EXISTS (SELECT 1 FROM creature_template WHERE entry=2057 AND AIName='SmartAI' AND ScriptName='')
    AND (SELECT COUNT(*) FROM smart_scripts WHERE (entryorguid,source_type,id,link,event_type,event_param1,action_type,action_param1,target_type) IN
        ((2057,0,0,0,19,309,1,0,1),
         (2057,0,1,0,52,0,12,1981,8),(2057,0,2,0,52,0,12,1981,8),
         (2057,0,3,4,7,0,15,309,18),(2057,0,4,0,61,0,1,1,1)))=5
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=2057 AND source_type=0 AND id BETWEEN 0 AND 4)=5
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry=2057 AND SourceId=0 AND SourceGroup BETWEEN 1 AND 5);

SET @shipment_new = EXISTS (SELECT 1 FROM creature_template WHERE entry=2057 AND AIName='SmartAI' AND ScriptName='npc_huldar_shipment_defense')
    AND NOT EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=2057 AND source_type=0 AND id BETWEEN 0 AND 4);

SET @shipment_guard = IF((@shipment_old OR @shipment_new)
    AND EXISTS (SELECT 1 FROM quest_template_addon WHERE ID=309 AND SpecialFlags & 2 AND PrevQuestID=454 AND NextQuestID=13650)
    AND NOT EXISTS (SELECT 1 FROM quest_objectives WHERE QuestID=309)
    AND EXISTS (SELECT 1 FROM creature_queststarter WHERE id=2057 AND quest=309)
    AND EXISTS (SELECT 1 FROM creature_questender WHERE id=1344 AND quest=309)
    AND EXISTS (SELECT 1 FROM creature WHERE guid=96065 AND id=2057 AND map=0)
    AND EXISTS (SELECT 1 FROM creature_template WHERE entry=1380)
    AND EXISTS (SELECT 1 FROM creature_template WHERE entry=1981 AND faction=54)
    AND (SELECT COUNT(*) FROM smart_scripts WHERE (entryorguid,source_type,id,link,event_type,action_type,action_param1,target_type) IN
        ((2057,0,5,0,60,15,273,18),(2057,0,6,0,60,15,13639,18)))=2,
    'DO 0', 'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''Protecting the Shipment source differs from verified data''');
PREPARE shipment_guard FROM @shipment_guard;
EXECUTE shipment_guard;
DEALLOCATE PREPARE shipment_guard;

UPDATE creature_template SET ScriptName='npc_huldar_shipment_defense' WHERE entry=2057 AND @shipment_old;
DELETE FROM smart_scripts WHERE @shipment_old AND entryorguid=2057 AND source_type=0 AND id BETWEEN 0 AND 4;
COMMIT;