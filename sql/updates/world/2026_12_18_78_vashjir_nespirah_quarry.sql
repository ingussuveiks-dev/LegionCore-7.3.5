-- Restore original lower-pit enchantresses from TDB 735.00 for the seven-kill objective.
INSERT INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES
(299146,41467,0,5144,4962,1,1,-6484.81,3935.58,-469.995,5.39082,120),
(299147,41467,0,5144,4962,1,1,-6547.11,3960.74,-469.898,0.406221,120),
(299150,41467,0,5144,4962,1,1,-6535.37,3742.35,-470.198,0.0444853,120),
(299151,41467,0,5144,4962,1,1,-6645.47,3888.58,-469.4,4.68693,120);

-- The Alliance follow-up requires both original quarry rewards. The linked Horde alternatives remain in quest_template_addon.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,25909,0,0,8,0,25907,0,0,0,0,'','Alliance Capture the Crab requires Slave Labor'),
(19,0,25909,0,0,8,0,25908,0,0,0,0,'','Alliance Capture the Crab requires Stick it to Them');
