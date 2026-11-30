-- The active Orgrimmar trainers can receive the two introductions.
-- The existing class and rewarded-introduction gates govern their follow-ups.
START TRANSACTION;

INSERT INTO creature_queststarter (id,quest)
SELECT 72939,27397
WHERE EXISTS (SELECT 1 FROM creature_questender WHERE id=72939 AND quest=27280)
    AND EXISTS (SELECT 1 FROM creature_queststarter WHERE id=3344 AND quest=27397)
    AND EXISTS (SELECT 1 FROM creature WHERE guid=264799 AND id=72939 AND map=1 AND zoneId=1637)
    AND EXISTS (SELECT 1 FROM creature_template WHERE entry=72939 AND npcflag&2=2)
    AND EXISTS (SELECT 1 FROM quest_template_addon WHERE ID=27397 AND AllowableClasses=64 AND PrevQuestID=27280)
    AND NOT EXISTS (SELECT 1 FROM creature_queststarter WHERE id=72939 AND quest=27397);

INSERT INTO creature_queststarter (id,quest)
SELECT 88705,27402
WHERE EXISTS (SELECT 1 FROM creature_questender WHERE id=88705 AND quest=27282)
    AND EXISTS (SELECT 1 FROM creature_queststarter WHERE id=3326 AND quest=27402)
    AND EXISTS (SELECT 1 FROM creature WHERE guid=264108 AND id=88705 AND map=1 AND zoneId=1637)
    AND EXISTS (SELECT 1 FROM creature_template WHERE entry=88705 AND npcflag&2=2)
    AND EXISTS (SELECT 1 FROM quest_template_addon WHERE ID=27402 AND AllowableClasses=256 AND PrevQuestID=27282)
    AND NOT EXISTS (SELECT 1 FROM creature_queststarter WHERE id=88705 AND quest=27402);

COMMIT;
