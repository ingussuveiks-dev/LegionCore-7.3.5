-- The native Order Hall criterion uses cast 224235. The old tree tracks a Hunter artifact tutorial.
UPDATE `quest_objectives` SET `ObjectID`=54238
WHERE `ID`=284384 AND `QuestID`=42517 AND `Type`=14 AND `ObjectID`=48406 AND `Amount`=1;

DELETE s FROM `quest_start_scripts` s
JOIN `quest_template` q ON q.`ID`=42517 AND q.`StartScript`=s.`id`
LEFT JOIN `quest_template` other ON other.`StartScript`=s.`id` AND other.`ID`<>q.`ID`
WHERE s.`id`=42517 AND other.`ID` IS NULL AND s.`delay`=0 AND s.`command`=7
  AND s.`datalong`=42517 AND s.`datalong2`=0 AND s.`dataint`=0
  AND s.`x`=0 AND s.`y`=0 AND s.`z`=0 AND s.`o`=0;
UPDATE `quest_template` q LEFT JOIN `quest_start_scripts` s ON s.`id`=q.`StartScript`
SET q.`StartScript`=0 WHERE q.`ID`=42517 AND q.`StartScript`=42517 AND s.`id` IS NULL;
UPDATE `quest_template_addon` SET `SpecialFlags`=`SpecialFlags` & ~2, `AllowableClasses`=256
WHERE `ID`=42517 AND `SpecialFlags`=2 AND `AllowableClasses`=0;

-- Keep the caster on the actual Dreadscar platform reached through the original 106618 gateway.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (19,0,42517,0,0,49,0,366,0,0,0,0,'','Ritual of Doom - Demonic Offering researched'),
       (17,0,223922,0,0,15,0,256,0,0,0,0,'','Ritual of Doom - Warlock channeler'),
       (17,0,223922,0,0,22,0,1107,0,0,0,0,'','Ritual of Doom - Dreadscar Rift'),
       (17,0,223922,0,0,29,0,106619,50,0,0,0,'','Ritual of Doom - return gateway on the platform'),
       (17,0,223922,0,0,49,0,366,0,0,0,0,'','Ritual of Doom - trained the class hall ritual'),
       (17,0,223922,0,0,9,0,41795,0,0,1,0,'','Ritual of Doom - no active Eredar Sisters summoning'),
       (23,7875,16,0,2,15,0,256,0,0,0,0,'','Dreadscar platform - Warlock with continuing access'),
       (23,7875,16,0,2,49,0,366,0,0,0,0,'','Dreadscar platform - Demonic Offering trained'),
       (23,7875,16,0,3,15,0,256,0,0,0,0,'','Dreadscar platform - Warlock eligible to assist'),
       (23,7875,16,0,3,8,0,41795,0,0,0,0,'','Dreadscar platform - Summoning the Sisters already rewarded'),
       (22,1,108018,0,0,9,0,42517,0,0,0,0,'','Archivist Melinda - player has the Ritual of Doom tutorial');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT `SourceTypeOrReferenceId`,`SourceGroup`,227892,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`
FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceEntry`=223922 AND `Comment` LIKE 'Ritual of Doom - %';

-- Retain the research gossip and credit the real Archivist interaction.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=108018 AND `AIName`='' AND `ScriptName`='';
INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`Difficulties`,`event_type`,`event_chance`,`action_type`,`action_param1`,`target_type`,`comment`)
VALUES (108018,0,0,'',64,100,33,108018,7,'Archivist Melinda - credit the active tutorial on actual gossip');
