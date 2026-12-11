-- The placed Ogre Spike uses the original spell 150348, which sends event 38226.
UPDATE `gameobject_template` SET `Data1`=33467
WHERE `entry`=227291 AND `type`=10 AND `Data1`=0 AND `Data10`=150348;

-- Gate the spell to the arena and the live quest, with one Bult in the ring at a time.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
 `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
 `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (17,0,150348,0,0,9,0,33467,0,0,0,0,'','Ogre Spike requires The Fall of the Warlord'),
       (17,0,150348,0,0,23,0,6867,0,0,0,0,'','Ogre Spike must be used at the Circle of Blood'),
       (17,0,150348,0,0,30,0,227291,5,0,0,0,'','Place the heads at the original Ogre Spike'),
       (17,0,150348,0,0,29,0,73763,100,0,1,0,'','One Warlord Bult encounter in the arena');

-- Repurpose the old static Bult placement as the arena event endpoint.
SET @bult_event_exists := (SELECT COUNT(*) FROM `event_scripts` WHERE `id`=38226);
INSERT INTO `event_scripts` (`id`,`delay`,`command`,`datalong`,`datalong2`,`dataint`,`x`,`y`,`z`,`o`)
SELECT 38226,0,10,73763,300000,0,`position_x`,`position_y`,`position_z`,`orientation`
FROM `creature`
WHERE `guid`=1000014 AND `id`=73763 AND `map`=1116 AND `areaId`=6867
AND @bult_event_exists=0;

DELETE FROM `creature`
WHERE `guid`=1000014 AND `id`=73763 AND `map`=1116 AND `areaId`=6867
AND EXISTS (SELECT 1 FROM `event_scripts` WHERE `id`=38226 AND `command`=10 AND `datalong`=73763);
