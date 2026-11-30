-- Restore the original Open lock on the outdoor Defiled Relic chest.
UPDATE gameobject_template AS chest
SET chest.Data0=1691
WHERE chest.entry=196395 AND chest.type=3 AND chest.displayId=406
  AND chest.Data0=0 AND chest.Data1=196395 AND chest.Data3=1 AND chest.questItem1=49194
  AND EXISTS (SELECT 1 FROM gameobject
    WHERE guid=53967 AND id=chest.entry AND map=1 AND zoneId=405 AND areaId=607)
  AND EXISTS (SELECT 1 FROM gameobject_loot_template
    WHERE Entry=chest.Data1 AND Item=49194 AND QuestRequired=1);
