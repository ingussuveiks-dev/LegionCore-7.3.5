-- Chawg opens the command-center assault after Hackel rewards Blacken the Skies.
UPDATE quest_template_addon
SET PrevQuestID=24430
WHERE ID=24439 AND PrevQuestID=0 AND NextQuestID=0 AND ExclusiveGroup=0;

-- Keep Kroum's original, separately accepted delivery to Ashenvale after Chawg's reward.
UPDATE quest_template_addon
SET PrevQuestID=24439
WHERE ID=24463 AND PrevQuestID=0 AND NextQuestID=13866 AND ExclusiveGroup=0;

-- The original one-head objective also needs its native quest-drop cleanup record.
UPDATE quest_template
SET ItemDrop1=49674, ItemDropQuantity1=1
WHERE ID=24439 AND ItemDrop1=0 AND ItemDropQuantity1=0
  AND ItemDrop2=0 AND ItemDrop3=0 AND ItemDrop4=0;
