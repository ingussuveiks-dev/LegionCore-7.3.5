-- Affected players can request the same supplied Rod from its original questgiver.
UPDATE creature_template AS t
SET t.ScriptName='npc_ashenvale_raene_rod_recovery'
WHERE t.entry=3691 AND t.gossip_menu_id=0 AND t.npcflag=3 AND t.AIName='SmartAI' AND t.ScriptName=''
  AND EXISTS (SELECT 1 FROM creature AS c WHERE c.id=t.entry AND c.guid=112498 AND c.map=1 AND c.zoneId=331 AND c.areaId=415)
  AND EXISTS (SELECT 1 FROM creature_queststarter AS q WHERE q.id=t.entry AND q.quest=26480)
  AND EXISTS (SELECT 1 FROM quest_template AS q WHERE q.ID=26480 AND q.StartItem=46739)
  AND EXISTS (SELECT 1 FROM quest_objectives AS o WHERE o.QuestID=26481 AND o.Type=1 AND o.ObjectID=46739 AND o.Amount=1)
  AND EXISTS (SELECT 1 FROM gossip_menu_option AS g WHERE g.MenuID=3897 AND g.OptionID=0);
