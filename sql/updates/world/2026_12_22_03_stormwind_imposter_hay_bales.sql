START TRANSACTION;

UPDATE creature_template
SET ScriptName='npc_stormwind_imposter_hay_bale'
WHERE entry=111249 AND ScriptName IN ('','npc_stormwind_imposter_hay_bale');

-- Video landmarks projected onto the 7.3.5 walkable surfaces: Lion's Rest stairs,
-- the Old Town arch, and the SI:7 landing opposite Osborne the Night Man.
INSERT IGNORE INTO creature (guid,id,map,zoneId,areaId,spawnMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
VALUES
(11712080,111249,0,1519,5154,1,'7434',-8841.648,899.295,97.760,0,300),
(11712081,111249,0,1519,5149,1,'7434',-8702.790,463.000,96.405,0,300),
(11712082,111249,0,1519,5149,1,'7434',-8748.543,381.449,100.816,0,300);

-- Keep NPC 111249's existing click row and the native 221482/8122 template.
INSERT IGNORE INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
    ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, ErrorTextId, ScriptName, Comment)
VALUES (18,111249,221481,0,0,9,0,37689,0,0,0,0,'','The Imposter - Active attempt required for the hay bale');

INSERT IGNORE INTO spell_script_names (spell_id, ScriptName)
VALUES (221481,'spell_stormwind_imposter_hay_charge'), (221482,'spell_stormwind_imposter_hay_shelter');

INSERT IGNORE INTO areatrigger_scripts (entry, ScriptName)
VALUES (12350,'at_stormwind_imposter_hay_shelter');

COMMIT;
