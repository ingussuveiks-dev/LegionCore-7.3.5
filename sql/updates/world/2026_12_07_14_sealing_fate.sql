-- The paid Seal of Inevitable Fate routes use both Ashran questgivers.
INSERT IGNORE INTO creature_queststarter (id,quest) VALUES
    (87391,36054),(87391,37454),(87391,37455),(87391,36055),(87391,37452),(87391,37453),(87391,36056),(87391,37456),(87391,37457),
    (88570,36054),(88570,37454),(88570,37455),(88570,36055),(88570,37452),(88570,37453),(88570,36056),(88570,37456),(88570,37457);
INSERT IGNORE INTO creature_questender (id,quest) VALUES
    (87391,36054),(87391,37454),(87391,37455),(87391,36055),(87391,37452),(87391,37453),(87391,36056),(87391,37456),(87391,37457),
    (88570,36054),(88570,37454),(88570,37455),(88570,36055),(88570,37452),(88570,37453),(88570,36056),(88570,37456),(88570,37457);

-- The live 6.2 costs replace older Tempered Fate prices on the upper tiers.
UPDATE quest_objectives SET Amount=1000 WHERE ID=276239 AND QuestID=37452 AND Type=4 AND ObjectID=823 AND Amount=2000;
UPDATE quest_objectives SET Amount=2000 WHERE ID=276240 AND QuestID=37453 AND Type=4 AND ObjectID=823 AND Amount=4000;
UPDATE quest_objectives SET Amount=2000 WHERE ID=276243 AND QuestID=37456 AND Type=4 AND ObjectID=824 AND Amount=600;
UPDATE quest_objectives SET Amount=4000 WHERE ID=276244 AND QuestID=37457 AND Type=4 AND ObjectID=824 AND Amount=1200;

-- Count actual purchases and the Armory receipt, not all earnings of this currency.
DELETE FROM conditions
WHERE SourceTypeOrReferenceId=19 AND SourceGroup=0 AND SourceId=0 AND ElseGroup=0
  AND SourceEntry IN(36055,36056,37452,37453,37456,37457)
  AND ConditionTypeOrReference=59 AND ConditionTarget=0 AND ConditionValue1=1129
  AND ConditionValue2=0 AND ConditionValue3=3 AND NegativeCondition=0;
