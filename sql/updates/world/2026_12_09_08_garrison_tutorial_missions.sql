-- The first Frostwall and Lunarfall followers share the same faction-specific follower row.
UPDATE `garrison_mission_line`
SET `ReqGarrFollowerID`=34
WHERE `ID`=2 AND `NextMission`=3 AND `ReqGarrFollowerID`=0;
