-- Coordinates for empty Draenor quest-offer markers in existing Legion definitions.
-- Source: TrinityCore 28153, except the two matching 34770 points from 52106.
START TRANSACTION;

CREATE TEMPORARY TABLE draenor_offer_poi_plan (
    QuestID INT NOT NULL, BlobIndex INT NOT NULL, Idx1 INT NOT NULL,
    WorldMapAreaId INT NOT NULL, Floor INT NOT NULL, SpawnTrackingID INT NOT NULL,
    X INT NOT NULL, Y INT NOT NULL, VerifiedBuild SMALLINT NOT NULL,
    PRIMARY KEY (QuestID, Idx1)
) ENGINE=InnoDB;

INSERT INTO draenor_offer_poi_plan VALUES
    (33135, 0, 2, 946, 0, 804744, 1385, 991, 28153),
    (33269, 0, 2, 947, 0, 798420, 1512, 308, 28153),
    (33484, 0, 1, 941, 2, 833129, 6581, 5622, 28153),
    (33484, 1, 2, 941, 2, 863349, 6585, 5625, 28153),
    (33871, 0, 1, 946, 0, 871125, 2716, 1821, 28153),
    (33874, 0, 2, 946, 0, 843369, 2413, 1932, 28153),
    (33882, 0, 3, 946, 0, 843156, 1843, 3675, 28153),
    (33898, 0, 3, 941, 4, 840088, 6672, 6030, 28153),
    (34102, 0, 2, 949, 0, 852981, 5428, 2453, 28153),
    (34228, 0, 2, 941, 0, 853726, 7793, 5560, 28153),
    (34229, 0, 3, 941, 0, 853728, 7795, 5565, 28153),
    (34277, 0, 2, 941, 0, 853726, 7793, 5560, 28153),
    (34278, 0, 2, 941, 0, 853728, 7795, 5565, 28153),
    (34292, 0, 2, 941, 0, 853726, 7793, 5560, 28153),
    (34293, 0, 2, 941, 0, 855782, 7678, 6164, 28153),
    (34293, 1, 3, 941, 0, 860758, 7679, 6291, 28153),
    (34403, 0, 2, 946, 0, 859460, 2421, 2754, 28153),
    (34403, 1, 3, 946, 0, 859472, 2532, 2726, 28153),
    (34406, 0, 2, 946, 0, 859460, 2421, 2754, 28153),
    (34406, 1, 3, 946, 0, 859472, 2532, 2726, 28153),
    (34415, 0, 2, 946, 0, 859460, 2421, 2754, 28153),
    (34415, 1, 3, 946, 0, 859472, 2532, 2726, 28153),
    (34447, 0, 2, 946, 0, 859470, 2421, 2754, 28153),
    (34447, 1, 3, 946, 0, 859471, 2532, 2727, 28153),
    (34448, 0, 2, 946, 0, 859460, 2421, 2754, 28153),
    (34448, 1, 3, 946, 0, 859472, 2532, 2726, 28153),
    (34721, 0, 1, 946, 0, 871125, 2716, 1821, 28153),
    (34747, 0, 1, 950, 0, 891761, 2670, 5662, 28153),
    (34747, 1, 2, 950, 0, 891774, 3154, 4622, 28153),
    (34761, 0, 5, 946, 0, 872946, 2429, 2085, 28153),
    (34770, 0, 1, 950, 0, 891761, 2670, 5662, 0),
    (34770, 1, 2, 950, 0, 891774, 3154, 4622, 0),
    (34776, 0, 3, 946, 0, 873598, 2320, 2370, 28153),
    (34777, 0, 3, 946, 0, 873599, 2397, 2409, 28153),
    (35101, 0, 3, 950, 0, 885014, 3266, 6124, 28153);

-- Keep populated sets and require the unique existing Legion definition to match.
CREATE TEMPORARY TABLE draenor_offer_poi_eligible AS
SELECT b.QuestID, b.Idx1
FROM quest_poi AS b
JOIN draenor_offer_poi_plan AS expected USING (QuestID, Idx1)
GROUP BY b.QuestID, b.Idx1
HAVING COUNT(*) = 1 AND SUM(
    b.BlobIndex = expected.BlobIndex AND b.ObjectiveIndex = 32 AND b.QuestObjectiveID = 0
    AND b.QuestObjectID = 0 AND b.MapID = 1116 AND b.WorldMapAreaId = expected.WorldMapAreaId
    AND b.Floor = expected.Floor AND b.Priority = 0 AND b.Flags = 0 AND b.WorldEffectID = 0
    AND b.PlayerConditionID = 0 AND b.WoDUnk1 = expected.SpawnTrackingID AND b.AlwaysAllowMergingBlobs = 0
) = 1;

DELETE eligible FROM draenor_offer_poi_eligible AS eligible
JOIN quest_poi_points AS existing USING (QuestID, Idx1);

INSERT INTO quest_poi_points (QuestID, Idx1, Idx2, X, Y, VerifiedBuild)
SELECT expected.QuestID, expected.Idx1, 0, expected.X, expected.Y, expected.VerifiedBuild
FROM draenor_offer_poi_plan AS expected
JOIN draenor_offer_poi_eligible USING (QuestID, Idx1);

DROP TEMPORARY TABLE draenor_offer_poi_eligible;
DROP TEMPORARY TABLE draenor_offer_poi_plan;
COMMIT;
