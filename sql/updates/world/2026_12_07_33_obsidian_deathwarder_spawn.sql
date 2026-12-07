-- The 7.3.5 rare uses entry 125951. The older 104733 quest objective has no confirmed death alias.
START TRANSACTION;

INSERT IGNORE INTO `creature_template`
    (`entry`,`minlevel`,`maxlevel`,`exp`,`faction`,`npcflag`,`unit_flags`,`baseattacktime`,
     `rangeattacktime`,`unit_class`,`lootid`,`AIName`,`flags_extra`,`WorldEffects`,`PassiveSpells`)
VALUES
    (125951,110,110,6,35,1,2,2000,2000,1,125951,'SmartAI',512,'','');

-- Lower walkable surface of Slave Enclave WMO group 47206.
INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,
     `orientation`,`spawntimesecs`)
VALUES
    (25310150,125951,1220,7503,8096,1,1,3034.6,4220.64,657.262,0.49,180);

INSERT IGNORE INTO `smart_scripts`
    (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_chance`,`event_flags`,
     `event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,
     `target_type`,`comment`)
VALUES
    (125951,0,0,1,64,100,1,0,0,0,0,2,14,1,'Obsidian Deathwarder - On greeting - Become hostile'),
    (125951,0,1,2,61,100,0,0,0,0,0,19,2,1,'Obsidian Deathwarder - On greeting - Become attackable'),
    (125951,0,2,3,61,100,0,0,0,0,0,83,1,1,'Obsidian Deathwarder - On greeting - Stop offering gossip'),
    (125951,0,3,4,61,100,0,0,0,0,0,8,2,1,'Obsidian Deathwarder - On greeting - Become aggressive'),
    (125951,0,4,5,61,100,0,0,0,0,0,72,0,7,'Obsidian Deathwarder - On greeting - Close the gossip window'),
    (125951,0,5,0,61,100,0,0,0,0,0,49,0,7,'Obsidian Deathwarder - On greeting - Attack the challenger'),
    (125951,0,6,7,25,100,0,0,0,0,0,2,0,1,'Obsidian Deathwarder - On reset - Restore friendly faction'),
    (125951,0,7,8,61,100,0,0,0,0,0,18,2,1,'Obsidian Deathwarder - On reset - Restore protection'),
    (125951,0,8,9,61,100,0,0,0,0,0,82,1,1,'Obsidian Deathwarder - On reset - Restore gossip'),
    (125951,0,9,0,61,100,0,0,0,0,0,8,0,1,'Obsidian Deathwarder - On reset - Become passive'),
    (125951,0,10,0,0,100,0,2500,3500,7500,10000,11,207315,2,'Obsidian Deathwarder - In combat - Slag Bolt'),
    (125951,0,11,0,0,100,0,5500,7000,12500,15500,11,207294,2,'Obsidian Deathwarder - In combat - Molten Eruption'),
    (125951,0,12,0,0,100,0,8500,11000,15000,18000,11,207298,2,'Obsidian Deathwarder - In combat - Lava Extrusion'),
    (125951,0,13,0,21,100,0,0,0,0,0,78,0,1,'Obsidian Deathwarder - At home - Reset encounter');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (22,1,125951,0,0,36,0,0,0,0,0,0,'','Obsidian Deathwarder - Challenger must be alive');

COMMIT;
