START TRANSACTION;

INSERT INTO creature_summon_groups
  (summonerId,summonerType,groupId,entry,position_x,position_y,position_z,orientation,count,actionType,distance,summonType,summonTime)
SELECT 41071,0,0,c.id,c.position_x,c.position_y,c.position_z,c.orientation,1,0,0,1,300000
FROM creature AS c
WHERE c.guid=240046 AND c.id=41063 AND c.map=1 AND c.zoneId=406 AND c.areaId=461 AND c.spawntimesecs=300
  AND EXISTS (SELECT 1 FROM creature_queststarter WHERE id=41071 AND quest=25669)
  AND EXISTS (SELECT 1 FROM creature_template WHERE entry=41071 AND AIName='SmartAI' AND ScriptName='')
  AND NOT EXISTS (SELECT 1 FROM creature_summon_groups WHERE summonerId=41071 AND summonerType=0 AND groupId=0);

UPDATE creature_template AS t
SET t.ScriptName='npc_windshear_huntress_illiona'
WHERE t.entry=41071 AND t.AIName='SmartAI' AND t.ScriptName=''
  AND EXISTS (SELECT 1 FROM creature AS il WHERE il.guid=142949 AND il.id=t.entry AND il.map=1 AND il.zoneId=406 AND il.areaId=461)
  AND EXISTS (SELECT 1 FROM creature AS c JOIN creature_summon_groups AS g
    ON g.entry=c.id AND g.position_x=c.position_x AND g.position_y=c.position_y AND g.position_z=c.position_z AND g.orientation=c.orientation
    WHERE c.guid=240046 AND c.id=41063 AND c.map=1 AND c.zoneId=406 AND c.areaId=461
      AND g.summonerId=t.entry AND g.summonerType=0 AND g.groupId=0 AND g.summonType=1 AND g.summonTime=300000);

DELETE c FROM creature AS c
JOIN creature_summon_groups AS g
  ON g.entry=c.id AND g.position_x=c.position_x AND g.position_y=c.position_y AND g.position_z=c.position_z AND g.orientation=c.orientation
JOIN creature_template AS t ON t.entry=g.summonerId AND t.AIName='SmartAI' AND t.ScriptName='npc_windshear_huntress_illiona'
WHERE c.guid=240046 AND c.id=41063 AND c.map=1 AND c.zoneId=406 AND c.areaId=461 AND c.spawntimesecs=300
  AND g.summonerId=41071 AND g.summonerType=0 AND g.groupId=0 AND g.summonType=1 AND g.summonTime=300000;

COMMIT;
