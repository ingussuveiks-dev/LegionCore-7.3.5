-- Restore the released 26972 item and quantity for five existing profession rotations.
START TRANSACTION;

UPDATE `quest_objectives`
SET `ObjectID`=126992, `Description`='', `VerifiedBuild`=25549
WHERE `ID`=282610 AND `QuestID`=41645 AND `Type`=1 AND `ObjectID`=126993 AND `Amount`=1;

UPDATE `quest_objectives`
SET `ObjectID`=130228, `Description`='', `VerifiedBuild`=25549
WHERE `ID`=282616 AND `QuestID`=41651 AND `Type`=1 AND `ObjectID`=130216 AND `Amount`=1;

UPDATE `quest_objectives`
SET `ObjectID`=136711, `Description`='', `VerifiedBuild`=25549
WHERE `ID`=282619 AND `QuestID`=41654 AND `Type`=1 AND `ObjectID`=130218 AND `Amount`=1;

UPDATE `quest_objectives`
SET `Amount`=2, `Description`='', `VerifiedBuild`=25549
WHERE `ID`=282622 AND `QuestID`=41657 AND `Type`=1 AND `ObjectID`=127837 AND `Amount`=5;

UPDATE `quest_objectives`
SET `ObjectID`=132500, `Description`='', `VerifiedBuild`=25549
WHERE `ID`=282640 AND `QuestID`=41675 AND `Type`=1 AND `ObjectID`=132510 AND `Amount`=1;

COMMIT;
