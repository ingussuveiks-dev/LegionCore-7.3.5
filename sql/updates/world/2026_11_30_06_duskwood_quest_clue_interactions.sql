-- A clue with a single quest uses the native goober quest-admission field.
UPDATE `gameobject_template` AS t
JOIN `quest_objectives` AS o ON o.`ObjectID`=t.`entry` AND o.`Type`=2 AND o.`Amount`=1
SET t.`Data1`=o.`QuestID`
WHERE t.`type`=10 AND t.`Data0`=0 AND t.`Data1`=0 AND t.`Data2`=0 AND t.`Data10`=0 AND t.`Data19`=0
  AND ((t.`entry`=204777 AND o.`QuestID`=26717) OR (t.`entry`=204816 AND o.`QuestID`=26723));
