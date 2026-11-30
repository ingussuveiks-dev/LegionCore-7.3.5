-- Restore both Crystal Clarity routes while retaining the Legion map catalog.
START TRANSACTION;

UPDATE `quest_poi` AS p
JOIN `quest_objectives` AS o ON o.`QuestID`=p.`QuestID` AND o.`StorageIndex`=0 AND o.`Type`=1 AND o.`ObjectID`=155832
SET p.`QuestObjectiveID`=o.`ID`
WHERE p.`QuestID`=32468 AND p.`BlobIndex`=0 AND p.`Idx1`=1 AND p.`ObjectiveIndex`=0
  AND p.`QuestObjectiveID`=269881 AND p.`QuestObjectID`=155832 AND p.`MapID`=0 AND p.`WorldMapAreaId`=37;

UPDATE `quest_poi` SET `MapID`=1,`WorldMapAreaId`=321,`WoDUnk1`=1453395
WHERE `QuestID`=32468 AND `BlobIndex`=0 AND `MapID`=0 AND `WorldMapAreaId`=301 AND `WoDUnk1`=1422513
  AND ((`Idx1`=0 AND `ObjectiveIndex`=-1) OR (`Idx1`=2 AND `ObjectiveIndex`=32));

INSERT INTO `quest_poi_points` (`QuestID`,`Idx1`,`Idx2`,`X`,`Y`,`VerifiedBuild`)
SELECT p.`QuestID`,p.`Idx1`,0,source.x,source.y,0
FROM `quest_poi` AS p
JOIN (
    SELECT 32468 AS quest,1 AS map,321 AS page,1666 AS x,-4106 AS y
    FROM `creature` AS c JOIN `creature_questender` AS r ON r.`id`=c.`id` AND r.`quest`=32468
    WHERE c.`guid`=12897439 AND c.`id`=16926 AND c.`map`=1 AND c.`zoneId`=1637
    UNION ALL
    SELECT 32469,0,301,-8259,657
    FROM `creature` AS c JOIN `creature_questender` AS r ON r.`id`=c.`id` AND r.`quest`=32469
    WHERE c.`guid`=12889907 AND c.`id`=16908 AND c.`map`=0 AND c.`zoneId`=1519
) AS source ON source.quest=p.`QuestID` AND source.map=p.`MapID` AND source.page=p.`WorldMapAreaId`
WHERE p.`BlobIndex`=0 AND ((p.`Idx1`=0 AND p.`ObjectiveIndex`=-1) OR (p.`Idx1`=2 AND p.`ObjectiveIndex`=32))
  AND NOT EXISTS (SELECT 1 FROM `quest_poi_points` AS point WHERE point.`QuestID`=p.`QuestID` AND point.`Idx1`=p.`Idx1`);

INSERT INTO `quest_poi_points` (`QuestID`,`Idx1`,`Idx2`,`X`,`Y`,`VerifiedBuild`)
SELECT p.`QuestID`,p.`Idx1`,0,ROUND(c.`position_x`),ROUND(c.`position_y`),0
FROM `quest_poi` AS p
JOIN `quest_objectives` AS o ON o.`ID`=p.`QuestObjectiveID` AND o.`QuestID`=p.`QuestID` AND o.`ObjectID`=155832
JOIN `creature` AS c ON c.`id`=130598 AND c.`guid`=12869432 AND c.`map`=0 AND c.`zoneId`=33 AND c.`areaId`=3357
WHERE p.`QuestID` IN(32468,32469) AND p.`BlobIndex`=0 AND p.`Idx1`=1 AND p.`ObjectiveIndex`=0
  AND p.`MapID`=0 AND p.`WorldMapAreaId`=37 AND p.`QuestObjectID`=155832
  AND NOT EXISTS (SELECT 1 FROM `quest_poi_points` AS point WHERE point.`QuestID`=p.`QuestID` AND point.`Idx1`=p.`Idx1`);

-- A canceled attempt should remove its one quest-only crystal.
UPDATE `quest_template` AS q
JOIN `quest_objectives` AS o ON o.`QuestID`=q.`ID` AND o.`StorageIndex`=0 AND o.`Type`=1 AND o.`ObjectID`=155832 AND o.`Amount`=1
SET q.`ItemDrop1`=155832,q.`ItemDropQuantity1`=1
WHERE q.`ID` IN(32468,32469) AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0;

COMMIT;
