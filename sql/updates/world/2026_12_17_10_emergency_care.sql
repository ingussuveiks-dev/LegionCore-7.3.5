-- Once a player heals Sage Liao, the recovered questgiver replaces the wounded version at the same place.
INSERT INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
SELECT 14620014,60785,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`
FROM `creature`
WHERE `guid`=146704447 AND `id`=60694 AND `map`=870
  AND NOT EXISTS (SELECT 1 FROM `creature` WHERE (`map`=870 AND `id`=60785) OR `guid`=14620014);

UPDATE `creature_template` SET `ScriptName`='npc_kun_lai_sage_liao'
WHERE `entry` IN (60694,60785) AND `ScriptName`='';

-- Credit casts from the shared actor must not block other players who help at the same time.
UPDATE `smart_scripts` SET `action_param2`=2
WHERE `entryorguid`=60694 AND `source_type`=0 AND `id`=0 AND `event_type`=8 AND `event_param1`=117472 AND `action_type`=11
  AND `action_param1`=117534 AND `action_param2`=0;

-- Sage Liao's belongings supply the original quest draught to each eligible player.
UPDATE `gameobject_template` SET `data8`=30794,`data30`=211510
WHERE `entry`=211510 AND `type`=3 AND `data1`=211510 AND `data8`=0 AND `data30`=0;
UPDATE `gameobject_loot_template` SET `Chance`=100,`QuestRequired`=1
WHERE `Entry`=211510 AND `Item`=81177 AND `Reference`=0 AND `QuestRequired`=0;
UPDATE `quest_template` SET `ItemDrop1`=81177,`ItemDropQuantity1`=1
WHERE `ID`=30794 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
     `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (22,1,60694,0,0,9,0,30794,0,0,0,0,'','Sage Liao - draught reaction requires active Emergency Care'),
    (4,211510,81177,0,0,9,0,30794,0,0,0,0,'','Sage Liao\'s belongings - require active Emergency Care'),
    (4,211510,81177,0,0,2,0,81177,1,0,1,0,'','Sage Liao\'s belongings - one carried draught at a time');
