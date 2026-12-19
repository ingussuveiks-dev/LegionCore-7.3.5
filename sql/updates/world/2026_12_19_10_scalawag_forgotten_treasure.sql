-- Use the native friendly Northsea Freebooters reaction after The Dead Rise!.
UPDATE spell_area AS area_row
LEFT JOIN spell_area AS present
  ON present.spell=44018 AND present.area=3990 AND present.quest_start=11504 AND present.aura_spell=0
SET area_row.spell=44018
WHERE area_row.spell=44017 AND area_row.area=3990 AND area_row.quest_start=11504 AND area_row.quest_end=0
  AND area_row.aura_spell=0 AND area_row.racemask=0 AND area_row.classmask=0 AND area_row.active_event=0
  AND area_row.gender=2 AND area_row.autocast=1 AND area_row.quest_start_status=64 AND area_row.quest_end_status=11
  AND present.spell IS NULL;

-- TDB 735.00 uses loot IDs 22926 and 22927. The same chests use their entries here.
UPDATE gameobject_loot_template SET Chance=100
WHERE (Entry=186885 AND Item=34069 AND ABS(Chance - 99.5492) < 0.001
    OR Entry=186886 AND Item=34070 AND ABS(Chance - 99.5698) < 0.001)
  AND Currency=0 AND Reference=0 AND QuestRequired=1 AND LootMode=1 AND GroupId=0
  AND MinCount=1 AND MaxCount=1;
