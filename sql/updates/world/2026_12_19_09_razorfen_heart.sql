-- TDB 735.00 records one guaranteed quest-only heart from the original Charlga.
UPDATE creature_loot_template SET Chance=100
WHERE Entry=4421 AND Item=5793 AND Currency=0 AND Reference=0 AND QuestRequired=1
  AND LootMode=1 AND GroupId=0 AND MinCount=1 AND MaxCount=1
  AND ABS(Chance - 70.1248) < 0.001;
