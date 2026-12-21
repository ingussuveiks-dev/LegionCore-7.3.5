-- Use the native quest-drop cleanup for the one head from Captain Grunwald.
UPDATE quest_template SET ItemDrop1=49540, ItemDropQuantity1=1
WHERE ID=14464 AND ItemDrop1=0 AND ItemDropQuantity1=0
  AND ItemDrop2=0 AND ItemDrop3=0 AND ItemDrop4=0;
