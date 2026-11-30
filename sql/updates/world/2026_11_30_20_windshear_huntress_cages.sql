START TRANSACTION;

-- Both quests already list their key in ItemDrop4 for native cleanup and loot admission.
UPDATE creature_loot_template
SET QuestRequired=1
WHERE Entry=41063 AND Item=55213 AND Reference=0 AND Chance=100 AND GroupId=0 AND MinCount=1 AND MaxCount=1 AND QuestRequired=0
  AND EXISTS (SELECT 1 FROM quest_template WHERE ID=25669 AND ItemDrop4=55213 AND ItemDropQuantity4=1);

-- Illiona's original cage is a keyed button like the other prison doors.
UPDATE gameobject_template
SET type=1,Data0=0,Data1=1885
WHERE entry=203171 AND type=10 AND displayId=7469 AND Data0=1885 AND Data1=0 AND Data3=125000
  AND EXISTS (SELECT 1 FROM gameobject WHERE guid=41283 AND id=203171 AND map=1 AND zoneId=406 AND areaId=461);

UPDATE gameobject_template
SET Data3=125000
WHERE entry=203164 AND type=1 AND displayId=7469 AND Data0=0 AND Data1=1875 AND Data3=0
  AND EXISTS (SELECT 1 FROM gameobject WHERE guid=41312 AND id=203164 AND map=1 AND zoneId=406 AND areaId=636);

-- The keyed button now sends Data 1/1 with the real opener to its paired captive.
-- Preserve the movement and despawn links on both captives.
DELETE FROM smart_scripts
WHERE source_type=1 AND id=0 AND link=0 AND event_type=70 AND event_param1=2
  AND action_type=45 AND action_param1=1 AND action_param2=1 AND target_type=19 AND target_param2=5
  AND (((entryorguid=203148 OR entryorguid BETWEEN 203154 AND 203167) AND target_param1=41070)
    OR (entryorguid=203171 AND target_param1=41071));

UPDATE smart_scripts
SET target_type=7,target_param1=0,target_param2=0,target_param3=0,comment='Paired cage opened - credit the key user'
WHERE source_type=0 AND id=0 AND link=1 AND event_type=38 AND event_param1=1 AND event_param2=1
  AND action_type=33 AND target_type=21 AND entryorguid IN(41070,41071) AND action_param1=entryorguid;

COMMIT;
