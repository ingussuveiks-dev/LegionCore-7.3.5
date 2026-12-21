-- Restore the two alternate summit gates and the three native return objects.
UPDATE gameobject_template SET ScriptName='go_azshara_pinnacle_trial_portal'
WHERE ((entry=195678 AND type=22 AND Data0=68698)
    OR (entry=195680 AND type=22 AND Data0=68697)
    OR (entry=195681 AND type=22 AND Data0=66827)
    OR (entry=196459 AND type=10 AND Data10=68696)
    OR (entry=196460 AND type=10 AND Data10=68695)
    OR (entry=196461 AND type=10 AND Data10=68694))
    AND ScriptName IN ('','go_azshara_pinnacle_trial_portal');

INSERT IGNORE INTO gameobject
    (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,
     spawntimesecs,animprogress,state,spawnMask,phaseMask)
VALUES
    (665942,195678,1,16,4801,4937.27,-6471.45,162.916,1.99439,0,0,-0.839951,-0.542663,120,255,1,1,1),
    (665943,195680,1,16,4801,4937.27,-6471.45,162.916,1.99439,0,0,-0.839951,-0.542663,120,255,1,1,1),
    (665944,195681,1,16,4799,4521.28,-5184.42,304.05,4.7058,0,0,-0.709433,0.704773,120,255,1,1,1),
    (665945,195681,1,16,5333,4599.7,-6798.01,212.431,0.272673,0,0,-0.135915,-0.990721,120,255,1,1,1),
    (665946,195681,1,16,4800,4402.14,-5092.02,336.041,3.27574,0,0,-0.997751,0.0670256,120,255,1,1,1);

INSERT INTO spell_target_position
    (id,target_map,target_position_x,target_position_y,target_position_z,target_orientation)
VALUES
    (66827,1,4936.822,-6460.640,160.730,3.338),
    (68697,1,4603.15,-6799.78,212.24,5.82),
    (68698,1,4518.00,-5186.65,304.09,3.75),
    (68699,1,4399.65,-5088.40,335.58,2.17)
ON DUPLICATE KEY UPDATE target_map=VALUES(target_map), target_position_x=VALUES(target_position_x),
    target_position_y=VALUES(target_position_y), target_position_z=VALUES(target_position_z),
    target_orientation=VALUES(target_orientation);

-- The three reveal auras can be selected at the summit and expire outside it.
INSERT IGNORE INTO spell_area
    (spell,area,quest_start,quest_end,aura_spell,racemask,classmask,active_event,gender,autocast,quest_start_status,quest_end_status)
VALUES
    (68694,4801,0,0,0,0,0,0,2,0,0,0),
    (68695,4801,0,0,0,0,0,0,2,0,0,0),
    (68696,4801,0,0,0,0,0,0,2,0,0,0);
