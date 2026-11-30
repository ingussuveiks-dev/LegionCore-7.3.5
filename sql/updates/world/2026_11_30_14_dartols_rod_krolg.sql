-- The original Ashenvale Krolg faction is hostile to ordinary players.
-- Dartol's Rod 65622 forces a friendly reaction with faction 575 of template 934.
UPDATE creature_template AS t
SET t.faction=934
WHERE t.entry=3897 AND t.faction=35 AND t.gossip_menu_id=3897 AND t.AIName='SmartAI' AND t.ScriptName=''
  AND EXISTS (SELECT 1 FROM creature AS c WHERE c.id=t.entry AND c.guid=113877 AND c.map=1 AND c.zoneId=331 AND c.areaId=4713)
  AND NOT EXISTS (SELECT 1 FROM creature AS c WHERE c.id=t.entry AND c.guid<>113877)
  AND EXISTS (SELECT 1 FROM creature_questender AS q WHERE q.id=t.entry AND q.quest=26480)
  AND EXISTS (SELECT 1 FROM creature_queststarter AS q WHERE q.id=t.entry AND q.quest=13989);
