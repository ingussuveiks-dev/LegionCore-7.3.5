UPDATE creature SET npcflag=npcflag|16777216
WHERE id=49910 AND map=0 AND zoneId=4922 AND areaId=5699 AND guid IN(118741,118742,118744,118745);

INSERT IGNORE INTO npc_spellclick_spells (npc_entry,spell_id,cast_flags,user_type,add_npc_flag)
VALUES (49910,92932,1,0,0);

INSERT IGNORE INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ElseGroup,ConditionTypeOrReference,
 ConditionTarget,ConditionValue1,ConditionValue2,NegativeCondition,Comment)
VALUES (18,49910,92932,0,9,0,28758,0,0,'Vermillion Vanguard - active Battle of Life and Death');

UPDATE creature_template SET ScriptName='npc_vermillion_vanguard',VehicleId=70,spell1=92915,spell2=92916,spell3=92918,speed_fly=3.0
WHERE entry=49914 AND AIName='' AND ScriptName IN('','npc_vermillion_vanguard') AND VehicleId IN(0,70);

UPDATE creature_template SET ScriptName='npc_vermillion_shadowdrake'
WHERE entry=49873 AND AIName='' AND ScriptName IN('','npc_vermillion_shadowdrake');

INSERT IGNORE INTO creature_template_movement (CreatureId,Ground,Swim,Flight,Rooted) VALUES (49914,0,0,2,0);
UPDATE creature_template_movement SET Flight=2 WHERE CreatureId IN(49873,49914) AND Flight IN(0,1,2);

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES
(92932,'spell_vermillion_vanguard_mount'),(92918,'spell_vermillion_finishing_strike');

INSERT IGNORE INTO spell_target_position (id,target_map,target_position_x,target_position_y,target_position_z,target_orientation)
VALUES (93065,0,-4146.0,-3600.69,214.271,0);

-- Historical 26365 enemy positions, with one actor at each unique site.
INSERT IGNORE INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,
 position_z,orientation,spawntimesecs,MovementType) VALUES
(14622210,49873,0,4922,5664,1,1,'',-3778.02,-3477.75,664.231,1.61665,120,0),
(14622211,49873,0,4922,5664,1,1,'',-3813.32,-3416.20,617.840,2.32011,120,0),
(14622212,49873,0,4922,5664,1,1,'',-3833.23,-3399.09,687.506,5.61933,120,0),
(14622213,49873,0,4922,5664,1,1,'',-3836.83,-3380.06,631.518,5.68680,120,0),
(14622214,49873,0,4922,5664,1,1,'',-3847.00,-3388.22,653.658,5.78644,120,0),
(14622215,49873,0,4922,5664,1,1,'',-3859.67,-3384.35,638.993,6.06651,120,0),
(14622216,49873,0,4922,5664,1,1,'',-3826.84,-3536.24,667.154,1.00542,120,0),
(14622217,49873,0,4922,5664,1,1,'',-3890.41,-3381.70,666.070,6.17782,120,0),
(14622218,49873,0,4922,5664,1,1,'',-3885.08,-3573.52,590.663,6.27817,120,0),
(14622219,49873,0,4922,5664,1,1,'',-3958.14,-3430.32,649.654,0.61504,120,0),
(14622220,49873,0,4922,5664,1,1,'',-3813.30,-3503.21,667.153,1.55771,120,0),
(14622221,49873,0,4922,5664,1,1,'',-3977.92,-3481.99,664.231,0.00000,120,0),
(14622222,49873,0,4922,5664,1,1,'',-3811.90,-3409.98,638.993,3.94444,120,0),
(14622223,49873,0,4922,5664,1,1,'',-3909.61,-3381.48,666.070,4.79965,120,0),
(14622224,49873,0,4922,5664,1,1,'',-3937.36,-3558.38,590.663,1.01229,120,0),
(14622225,49873,0,4922,5664,1,1,'',-3903.24,-3575.83,653.658,1.48353,120,0),
(14622226,49873,0,4922,5664,1,1,'',-3974.70,-3520.29,631.518,1.98531,120,0),
(14622227,49873,0,4922,5664,1,1,'',-3988.40,-3464.78,649.654,5.79449,120,0),
(14622228,49873,0,4922,5664,1,1,'',-3852.91,-3568.20,687.506,2.00713,120,0);
