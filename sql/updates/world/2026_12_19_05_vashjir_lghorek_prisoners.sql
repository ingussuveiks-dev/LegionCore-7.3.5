-- L'ghorek Prisoners (26144/26149). Requires go_vashjir_twilight_cage and spell_vashjir_twilight_cage_opening.
-- Restore the 16 Alliance cage/prisoner pairs from TDB 735.00 at their original transforms.
-- Reuse the local prisoners at those exact pairs. Keep the unpaired creature and all unrelated placements.
START TRANSACTION;
UPDATE creature SET unit_flags=CASE WHEN unit_flags=0 THEN 33536 ELSE unit_flags END, position_x=-6533.58, position_y=6835.88, position_z=-813.413, orientation=2.14675, spawntimesecs=120 WHERE guid=159718 AND id=42225 AND map=0 AND areaId=4971 AND ABS(position_x-(-6560.76))<0.015 AND ABS(position_y-(6871.81))<0.015;
UPDATE creature SET unit_flags=CASE WHEN unit_flags=0 THEN 33536 ELSE unit_flags END, position_x=-6655.02, position_y=6864.16, position_z=-805.34, orientation=6.05629, spawntimesecs=120 WHERE guid=159721 AND id=42225 AND map=0 AND areaId=4971 AND ABS(position_x-(-6678.66))<0.015 AND ABS(position_y-(6867.43))<0.015;
UPDATE creature SET unit_flags=CASE WHEN unit_flags=0 THEN 33536 ELSE unit_flags END, position_x=-6619.34, position_y=6799.76, position_z=-806.903, orientation=2.32129, spawntimesecs=120 WHERE guid=159720 AND id=42225 AND map=0 AND areaId=4971 AND ABS(position_x-(-6673.64))<0.015 AND ABS(position_y-(6850.17))<0.015;
UPDATE creature SET unit_flags=CASE WHEN unit_flags=0 THEN 33536 ELSE unit_flags END, position_x=-6656.89, position_y=6927.67, position_z=-803.154, orientation=4.39823, spawntimesecs=120 WHERE guid=159722 AND id=42225 AND map=0 AND areaId=4971 AND ABS(position_x-(-6713.27))<0.015 AND ABS(position_y-(6924.71))<0.015;
UPDATE creature SET unit_flags=CASE WHEN unit_flags=0 THEN 33536 ELSE unit_flags END, position_x=-6474.14, position_y=7042.6, position_z=-812.91, orientation=3.54302, spawntimesecs=120 WHERE guid=159715 AND id=42225 AND map=0 AND areaId=4971 AND ABS(position_x-(-6622.35))<0.015 AND ABS(position_y-(7032.33))<0.015;
UPDATE creature SET unit_flags=CASE WHEN unit_flags=0 THEN 33536 ELSE unit_flags END, position_x=-6561.3, position_y=7124.5, position_z=-797.689, orientation=3.9968, spawntimesecs=120 WHERE guid=159712 AND id=42225 AND map=0 AND areaId=4971 AND ABS(position_x-(-6553.78))<0.015 AND ABS(position_y-(7151.57))<0.015;
UPDATE creature SET unit_flags=CASE WHEN unit_flags=0 THEN 33536 ELSE unit_flags END, position_x=-6538.67, position_y=7006.66, position_z=-804.356, orientation=0.366519, spawntimesecs=120 WHERE guid=159716 AND id=42225 AND map=0 AND areaId=4971 AND ABS(position_x-(-6572.5))<0.015 AND ABS(position_y-(6998.23))<0.015;
UPDATE creature SET unit_flags=CASE WHEN unit_flags=0 THEN 33536 ELSE unit_flags END, position_x=-6688.92, position_y=6949.64, position_z=-798.068, orientation=4.64258, spawntimesecs=120 WHERE guid=159723 AND id=42225 AND map=0 AND areaId=4971 AND ABS(position_x-(-6705.21))<0.015 AND ABS(position_y-(6974.36))<0.015;
UPDATE creature SET unit_flags=CASE WHEN unit_flags=0 THEN 33536 ELSE unit_flags END, position_x=-6428.98, position_y=7081.31, position_z=-810.711, orientation=0.959931, spawntimesecs=120 WHERE guid=159709 AND id=42225 AND map=0 AND areaId=4971 AND ABS(position_x-(-6447.01))<0.015 AND ABS(position_y-(7079.91))<0.015;
UPDATE creature SET unit_flags=CASE WHEN unit_flags=0 THEN 33536 ELSE unit_flags END, position_x=-6603.99, position_y=7113.15, position_z=-792.013, orientation=5.49779, spawntimesecs=120 WHERE guid=159713 AND id=42225 AND map=0 AND areaId=4971 AND ABS(position_x-(-6603.58))<0.015 AND ABS(position_y-(7117.36))<0.015;
UPDATE creature SET unit_flags=CASE WHEN unit_flags=0 THEN 33536 ELSE unit_flags END, position_x=-6400.56, position_y=7006.15, position_z=-813.367, orientation=2.75762, spawntimesecs=120 WHERE guid=159708 AND id=42225 AND map=0 AND areaId=4971 AND ABS(position_x-(-6433.83))<0.015 AND ABS(position_y-(7020.51))<0.015;
UPDATE creature SET unit_flags=CASE WHEN unit_flags=0 THEN 33536 ELSE unit_flags END, position_x=-6563.49, position_y=6959.38, position_z=-805.035, orientation=5.51524, spawntimesecs=120 WHERE guid=159719 AND id=42225 AND map=0 AND areaId=4971 AND ABS(position_x-(-6603.27))<0.015 AND ABS(position_y-(6856))<0.015;
UPDATE creature SET unit_flags=CASE WHEN unit_flags=0 THEN 33536 ELSE unit_flags END, position_x=-6518.98, position_y=6961.99, position_z=-804.007, orientation=5.74213, spawntimesecs=120 WHERE guid=159717 AND id=42225 AND map=0 AND areaId=4971 AND ABS(position_x-(-6536.63))<0.015 AND ABS(position_y-(6971.46))<0.015;
UPDATE creature SET unit_flags=CASE WHEN unit_flags=0 THEN 33536 ELSE unit_flags END, position_x=-6624.1, position_y=7069.93, position_z=-789.382, orientation=1.43117, spawntimesecs=120 WHERE guid=159714 AND id=42225 AND map=0 AND areaId=4971 AND ABS(position_x-(-6624.57))<0.015 AND ABS(position_y-(7061.26))<0.015;
UPDATE creature SET unit_flags=CASE WHEN unit_flags=0 THEN 33536 ELSE unit_flags END, position_x=-6426.58, position_y=7162.5, position_z=-798.29, orientation=4.39823, spawntimesecs=120 WHERE guid=159710 AND id=42225 AND map=0 AND areaId=4971 AND ABS(position_x-(-6452.26))<0.015 AND ABS(position_y-(7142.83))<0.015;
UPDATE creature SET unit_flags=CASE WHEN unit_flags=0 THEN 33536 ELSE unit_flags END, position_x=-6391.14, position_y=7129.9, position_z=-803.692, orientation=3.52556, spawntimesecs=120 WHERE guid=159711 AND id=42225 AND map=0 AND areaId=4971 AND ABS(position_x-(-6470.56))<0.015 AND ABS(position_y-(7137.86))<0.015;

-- Horde has no corresponding cage transforms in the archives. Align the same model with its
-- 13 local L'ghorek prisoners, using the archived cage floor offset. Publish both factions' fixed scenery.
UPDATE creature SET phaseMask=1, spawntimesecs=120, unit_flags=CASE WHEN unit_flags=0 THEN 33536 ELSE unit_flags END WHERE guid BETWEEN 159725 AND 159737
    AND id=42234 AND map=0 AND areaId=4971 AND phaseMask=65534 AND PhaseId='';
INSERT IGNORE INTO gameobject (guid,id,map,zoneId,areaId,spawnMask,phaseMask,
    position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,
    spawntimesecs,animprogress,state,PhaseId) VALUES
    (240195,203705,0,5145,4971,1,1,-6533.55,6835.84,-813.611,2.16421,0,0,0.882948,0.469471,120,255,1,''),
    (240196,203705,0,5145,4971,1,1,-6655.2,6864.22,-805.622,6.12611,0,0,0.0784569,-0.996917,120,255,1,''),
    (240197,203705,0,5145,4971,1,1,-6619.28,6799.65,-807.127,2.32129,0,0,0.91706,0.398748,120,255,1,''),
    (240198,203705,0,5145,4971,1,1,-6656.81,6927.83,-803.412,4.31097,0,0,0.833884,-0.55194,120,255,1,''),
    (240199,203705,0,5145,4971,1,1,-6474.07,7042.58,-813.167,3.47321,0,0,0.986285,-0.16505,120,255,1,''),
    (240200,203705,0,5145,4971,1,1,-6561.25,7124.53,-797.9,3.97936,0,0,0.913544,-0.406741,120,255,1,''),
    (240201,203705,0,5145,4971,1,1,-6538.69,7006.64,-804.498,0.418879,0,0,0.207912,0.978148,120,255,1,''),
    (240202,203705,0,5145,4971,1,1,-6688.91,6949.73,-798.315,4.60767,0,0,0.743145,-0.669131,120,255,1,''),
    (240203,203705,0,5145,4971,1,1,-6429.03,7081.31,-810.884,0.925024,0,0,0.446198,0.894934,120,255,1,''),
    (240204,203705,0,5145,4971,1,1,-6603.98,7113.31,-792.496,5.42798,0,0,0.414691,-0.909963,120,255,1,''),
    (240205,203705,0,5145,4971,1,1,-6400.51,7006.12,-813.543,2.77507,0,0,0.983255,0.182237,120,255,1,''),
    (240206,203705,0,5145,4971,1,1,-6563.54,6959.44,-805.169,5.49779,0,0,0.382682,-0.92388,120,255,1,''),
    (240207,203705,0,5145,4971,1,1,-6518.97,6961.99,-804.196,5.74214,0,0,0.267235,-0.963631,120,255,1,''),
    (240208,203705,0,5145,4971,1,1,-6624.09,7070.01,-789.603,1.43117,0,0,0.656059,0.75471,120,255,1,''),
    (240209,203705,0,5145,4971,1,1,-6426.58,7162.49,-798.647,4.31097,0,0,0.833884,-0.55194,120,255,1,''),
    (240210,203705,0,5145,4971,1,1,-6391.03,7129.91,-803.952,3.52557,0,0,0.981627,-0.190811,120,255,1,''),
    (240211,203709,0,5145,4971,1,1,-6637.97,7038.28,-787.767,4.34347,0,0,0.8248052,-0.5654169,120,255,1,''),
    (240212,203709,0,5145,4971,1,1,-6553.76,7008.68,-802.307,0.934841,0,0,0.4505850,0.8927335,120,255,1,''),
    (240213,203709,0,5145,4971,1,1,-6460.5,7037.11,-815.266,2.84729,0,0,0.9891928,0.1466208,120,255,1,''),
    (240214,203709,0,5145,4971,1,1,-6471.27,7131.83,-802.283,1.21366,0,0,0.5702663,0.8214599,120,255,1,''),
    (240215,203709,0,5145,4971,1,1,-6572.55,7140.67,-793.825,5.27417,0,0,0.4833765,-0.8754126,120,255,1,''),
    (240216,203709,0,5145,4971,1,1,-6646.96,7081.58,-787.117,5.13673,0,0,0.5423466,-0.8401548,120,255,1,''),
    (240217,203709,0,5145,4971,1,1,-6712.37,6946.83,-792.184,5.52942,0,0,0.3680237,-0.9298164,120,255,1,''),
    (240218,203709,0,5145,4971,1,1,-6713.83,6888.4,-793.371,6.14203,0,0,0.0705191,-0.9975104,120,255,1,''),
    (240219,203709,0,5145,4971,1,1,-6698.44,6818.1,-796.672,0.48716,0,0,0.2411785,0.9704808,120,255,1,''),
    (240220,203709,0,5145,4971,1,1,-6568.26,6855.55,-816.438,6.0949,0,0,0.0940037,-0.9955719,120,255,1,''),
    (240221,203709,0,5145,4971,1,1,-6561.58,6972.34,-804.043,4.3631,0,0,0.8192160,-0.5734850,120,255,1,''),
    (240222,203709,0,5145,4971,1,1,-6428.3,7045.93,-815.479,0.471452,0,0,0.2335490,0.9723450,120,255,1,''),
    (240223,203709,0,5145,4971,1,1,-6529.57,6987.33,-804.929,0.188704,0,0,0.0942121,0.9955522,120,255,1,'');

-- Keep lock 1690 and the original quest display. The server script uses the opening hit and
-- paired living prisoner. The old activation spells and interaction conditions are absent in 26972.
UPDATE gameobject_template SET ScriptName='go_vashjir_twilight_cage', flags=(flags | 32) & ~4,
    Data10=0, Data22=0
    WHERE type=10 AND displayId=9643 AND Data0=1690 AND ScriptName=''
    AND ((entry=203705 AND Data1=26144) OR (entry=203709 AND Data1=26149));
UPDATE creature_template SET ScriptName='npc_vashjir_twilight_prisoner'
    WHERE entry IN(42225,42234) AND AIName='' AND ScriptName='';
INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES
    (3365,'spell_vashjir_twilight_cage_opening');

-- The normal starter loot gate suppresses keys after acceptance. Allow genuine replacement
-- from the original creatures when an active or unstarted rescue has no key in inventory or bank.
INSERT INTO item_template_addon (Id,FlagsCu) VALUES (57102,2),(57118,2)
    ON DUPLICATE KEY UPDATE FlagsCu=FlagsCu | 2;
DELETE FROM conditions WHERE SourceTypeOrReferenceId=1 AND SourceGroup IN(41652,41657)
    AND SourceEntry IN(57102,57118) AND Comment LIKE 'Lghorek cage key - %';
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,
    ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,
    NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
    (1,41652,57102,0,0,6,0,469,0,0,0,0,'','Lghorek cage key - faction'),
    (1,41652,57102,0,0,2,0,57102,1,1,1,0,'','Lghorek cage key - missing key'),
    (1,41652,57102,0,0,14,0,26144,0,0,0,0,'','Lghorek cage key - quest state'),
    (1,41652,57102,0,1,6,0,469,0,0,0,0,'','Lghorek cage key - faction'),
    (1,41652,57102,0,1,2,0,57102,1,1,1,0,'','Lghorek cage key - missing key'),
    (1,41652,57102,0,1,9,0,26144,0,0,0,0,'','Lghorek cage key - quest state'),
    (1,41652,57118,0,0,6,0,67,0,0,0,0,'','Lghorek cage key - faction'),
    (1,41652,57118,0,0,2,0,57118,1,1,1,0,'','Lghorek cage key - missing key'),
    (1,41652,57118,0,0,14,0,26149,0,0,0,0,'','Lghorek cage key - quest state'),
    (1,41652,57118,0,1,6,0,67,0,0,0,0,'','Lghorek cage key - faction'),
    (1,41652,57118,0,1,2,0,57118,1,1,1,0,'','Lghorek cage key - missing key'),
    (1,41652,57118,0,1,9,0,26149,0,0,0,0,'','Lghorek cage key - quest state'),
    (1,41657,57102,0,0,6,0,469,0,0,0,0,'','Lghorek cage key - faction'),
    (1,41657,57102,0,0,2,0,57102,1,1,1,0,'','Lghorek cage key - missing key'),
    (1,41657,57102,0,0,14,0,26144,0,0,0,0,'','Lghorek cage key - quest state'),
    (1,41657,57102,0,1,6,0,469,0,0,0,0,'','Lghorek cage key - faction'),
    (1,41657,57102,0,1,2,0,57102,1,1,1,0,'','Lghorek cage key - missing key'),
    (1,41657,57102,0,1,9,0,26144,0,0,0,0,'','Lghorek cage key - quest state'),
    (1,41657,57118,0,0,6,0,67,0,0,0,0,'','Lghorek cage key - faction'),
    (1,41657,57118,0,0,2,0,57118,1,1,1,0,'','Lghorek cage key - missing key'),
    (1,41657,57118,0,0,14,0,26149,0,0,0,0,'','Lghorek cage key - quest state'),
    (1,41657,57118,0,1,6,0,67,0,0,0,0,'','Lghorek cage key - faction'),
    (1,41657,57118,0,1,2,0,57118,1,1,1,0,'','Lghorek cage key - missing key'),
    (1,41657,57118,0,1,9,0,26149,0,0,0,0,'','Lghorek cage key - quest state');
COMMIT;
