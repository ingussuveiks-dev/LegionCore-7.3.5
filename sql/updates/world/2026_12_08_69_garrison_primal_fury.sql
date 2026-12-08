-- The original objective templates at the archived 22908 quest POIs.
INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`modelid`,
     `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES
    (25394052,85053,1116,6662,7391,1,1,'',0,4067,1844,122.986,5.1,120),
    (25394053,85054,1116,6662,7391,1,1,'',0,4069,1843,122.968,5.1,120),
    (25394054,85042,1116,6662,7389,1,1,'',0,4301,1712,126.739,3.8,60),
    (25394055,85046,1116,6662,7389,1,1,'',0,4188,1676,147.613,1.9,60),
    (25394056,85252,1116,6662,7391,1,1,'',0,4127,1808,119.991,4.1,120),
    (25394057,85334,1116,6662,7391,1,1,'',0,4140,1816,119.161,4.1,120),
    (25394058,87764,1116,6662,7389,1,1,'',60510,4188,1676,147.613,1.9,120);

UPDATE `creature_template` SET `ScriptName`='npc_primal_fury_story', `npcflag`=`npcflag` | 1,
    `minlevel`=100, `maxlevel`=100
WHERE `entry` IN (85053,85054,85252,85334) AND `ScriptName`='' AND `AIName`='';
UPDATE `creature_template` SET `ScriptName`='npc_primal_fury_story'
WHERE `entry`=87764 AND `ScriptName`='' AND `AIName`='';
UPDATE `creature_template` SET `ScriptName`='npc_primal_fury_boss', `faction`=14, `minlevel`=100, `maxlevel`=100, `baseattacktime`=2000
WHERE `entry` IN (85042,85046) AND `ScriptName`='' AND `AIName`='' AND `faction`=35;
UPDATE `creature_template` SET `RegenHealth`=0 WHERE `entry`=85042 AND `ScriptName`='npc_primal_fury_boss';
UPDATE `creature_template` SET `ScriptName`='npc_primal_fury_initiate', `faction`=14
WHERE `entry`=87267 AND `ScriptName`='' AND `AIName`='' AND `faction`=35;

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (13,1,170311,0,0,31,0,3,85252,0,0,0,'','Primal Fury: Thisalee at the Path of Glory'),
    (13,1,170413,0,0,31,0,3,85334,0,0,0,'','Primal Fury: Choluna at the Path of Glory'),
    (13,1,174604,0,0,31,0,3,85046,0,0,0,'','Primal Fury: Burning Blade Initiate reaches Azuka'),
    (19,0,37191,0,0,6,0,469,0,0,0,0,'condition_primal_fury_sanketsu','Sanketsu: Alliance after Azuka'),
    (19,0,37192,0,0,6,0,67,0,0,0,0,'condition_primal_fury_sanketsu','Sanketsu: Horde after Azuka');

-- Scene auras 170312 and 178459 use the same authored Grommash presentation.
INSERT INTO `spell_scene` (`SceneScriptPackageID`,`MiscValue`,`PlaybackFlags`,`CustomDuration`,`ScriptName`,`comment`)
SELECT 1009,854,16,105000,NULL,'Talador - The Worldrender Finale'
WHERE NOT EXISTS (SELECT 1 FROM `spell_scene` WHERE `MiscValue`=854);

-- The two original faction-specific spells both recruit follower 217.
UPDATE `quest_template` SET `RewardDisplaySpell1`=174618, `RewardSpell`=174618,
    `RewardItem1`=120311, `RewardAmount1`=1, `RewardItem2`=120312, `RewardAmount2`=1
WHERE `ID`=36341 AND `RewardSpell`=0 AND `RewardItem1`=0 AND `RewardItem2`=0;
UPDATE `quest_template` SET `RewardDisplaySpell1`=174619, `RewardSpell`=174619,
    `RewardItem1`=120311, `RewardAmount1`=1, `RewardItem2`=120312, `RewardAmount2`=1
WHERE `ID`=36342 AND `RewardSpell`=0 AND `RewardItem1`=0 AND `RewardItem2`=0;

-- The Alliance weapon quest's English text survives in the locale row.
UPDATE `quest_template` q JOIN `quest_template_locale` l ON l.`ID`=q.`ID` AND l.`locale`='enUS'
SET q.`LogTitle`=l.`LogTitle`, q.`LogDescription`=l.`LogDescription`,
    q.`QuestDescription`=COALESCE(q.`QuestDescription`,l.`QuestDescription`),
    q.`QuestCompletionLog`=COALESCE(q.`QuestCompletionLog`,l.`QuestCompletionLog`)
WHERE q.`ID`=37191 AND q.`LogTitle` IS NULL AND l.`LogTitle` IS NOT NULL;
