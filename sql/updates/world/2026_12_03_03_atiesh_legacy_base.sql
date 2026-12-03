-- C'Thun remains the quest-only source of the base for legacy holders of 9251.
INSERT INTO creature_loot_template
    (Entry, Item, Currency, Reference, Chance, QuestRequired, LootMode, GroupId, MinCount, MaxCount, Shared, Comment)
SELECT 15727, 22734, 0, 0, 100, 1, 3, 0, 1, 1, 0, 'C''Thun - Base of Atiesh (legacy quest 9251)'
WHERE EXISTS (SELECT 1 FROM creature_template WHERE entry = 15727 AND lootid = 15727)
  AND NOT EXISTS (SELECT 1 FROM creature_loot_template WHERE Entry = 15727 AND Item = 22734);
