START TRANSACTION;

-- The 7.3.5 quest POIs give the horizontal positions. Use the walkable
-- Stonefang floor and the foot of the overhang at the original gravesite.
INSERT IGNORE INTO creature
    (guid,id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,spawntimesecs)
VALUES (25319981,78989,1116,6720,6777,1,1,6119,4986,135.139,4.71,180),
       (25319982,84682,1116,6720,6777,1,1,6289,4689,142.221,4.1,180);

UPDATE creature_template SET ScriptName='npc_frostfire_kugra' WHERE entry=78989 AND AIName='' AND ScriptName='';
UPDATE creature_template SET ScriptName='npc_frostfire_waruk' WHERE entry=84494 AND AIName='' AND ScriptName='';
UPDATE creature_template SET ScriptName='npc_frostfire_waruk_grave' WHERE entry=84682 AND AIName='' AND ScriptName='';

UPDATE quest_template_addon SET RequiredSkillID=164,RequiredSkillPoints=1
WHERE ID IN(36205,36207,36230,36238) AND RequiredSkillID=0 AND RequiredSkillPoints=0;

UPDATE quest_template SET ItemDrop1=114964,ItemDropQuantity1=1,ItemDrop2=114977,ItemDropQuantity2=50
WHERE ID=36230 AND ItemDrop1=0 AND ItemDrop2=0;

INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ScriptName,Comment)
VALUES (19,0,36205,0,0,6,0,67,0,0,0,'','The Fractured Hammer - Horde'),
       (19,0,36207,0,0,6,0,67,0,0,0,'','Waruk the Frostforger - Horde'),
       (19,0,36230,0,0,6,0,67,0,0,0,'','The Restless Spirit - Horde'),
       (19,0,36238,0,0,6,0,67,0,0,0,'','Mending A Broken Heart - Horde'),
       (13,1,169335,0,0,31,0,3,0,0,0,'condition_frostfire_waruk_salvage','Salvage Armor - eligible Thunderlord corpse');

DELETE FROM spell_script_names WHERE spell_id=169335 AND ScriptName='spell_frostfire_waruk_salvage';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (169335,'spell_frostfire_waruk_salvage');

INSERT IGNORE INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,BroadcastTextID,comment)
VALUES (78989,0,0,'',12,1,100,86375,'Kugra - Mending A Broken Heart'),
       (84494,1,0,'',12,1,100,86379,'Waruk - Mending A Broken Heart'),
       (84494,2,0,'',12,1,100,86380,'Waruk - Mending A Broken Heart'),
       (78989,3,0,'',12,1,100,86381,'Kugra - Mending A Broken Heart'),
       (84494,4,0,'',12,1,100,86382,'Waruk - Mending A Broken Heart'),
       (78989,5,0,'',12,1,100,86386,'Kugra - Mending A Broken Heart'),
       (84494,6,0,'',12,1,100,86388,'Waruk - Mending A Broken Heart'),
       (78989,7,0,'',12,1,100,86392,'Kugra - Mending A Broken Heart'),
       (84494,8,0,'',12,1,100,86394,'Waruk - Mending A Broken Heart'),
       (78989,9,0,'',12,1,100,86397,'Kugra - Mending A Broken Heart');

COMMIT;
