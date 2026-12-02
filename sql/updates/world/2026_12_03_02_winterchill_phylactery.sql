-- Restore the quest-only Phylactery rate preserved in the 4.3.4 and 5.4.8 world data.
UPDATE creature_loot_template SET Chance=100
WHERE Entry=17767 AND Item=32459 AND Reference=0 AND QuestRequired=1 AND ROUND(Chance,4)=7.6129;
