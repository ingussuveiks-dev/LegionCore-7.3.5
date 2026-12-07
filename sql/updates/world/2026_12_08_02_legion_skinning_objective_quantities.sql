-- Restore the released 26972 item quantities using the matching 735.00 objective versions.
START TRANSACTION;

UPDATE `quest_objectives`
SET `Amount`=12, `Flags2`=1, `Description`='', `VerifiedBuild`=25549
WHERE `Type`=1 AND `Amount`=8 AND `Flags2`=0 AND (`QuestID`,`ID`,`ObjectID`) IN (
    (41233,282086,134131), (41322,282215,134806), (41323,282216,134807), (41333,282223,134810),
    (41334,282224,134811), (41336,282227,134812), (41340,282231,134814), (41342,282233,134816)
);

UPDATE `quest_objectives`
SET `Amount`=12, `Flags2`=1, `Description`='', `VerifiedBuild`=24330
WHERE `Type`=1 AND `Amount`=8 AND `Flags2`=0 AND (`QuestID`,`ID`,`ObjectID`) IN (
    (41238,282094,134132), (41324,282217,134808), (41337,282228,134813), (41343,282234,134817)
);

COMMIT;
