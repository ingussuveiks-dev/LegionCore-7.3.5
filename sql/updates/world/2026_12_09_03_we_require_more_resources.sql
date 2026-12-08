-- Gazlowe retains the reward relation for this companion to What We Got and What We Need.
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (78466,34844);

UPDATE `quest_template_addon` SET `PrevQuestID`=34378
WHERE `ID`=34844 AND `PrevQuestID`=0;

INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
    `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
    `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (19,0,34844,0,0,8,0,34822,0,0,0,0,'','We Require More Resources requires What We Need'),
    (19,0,34844,0,0,8,0,34824,0,0,0,0,'','We Require More Resources requires What We Got'),
    (19,0,34844,0,0,8,0,34823,0,0,0,0,'','We Require More Resources requires The Ogron Live?');

UPDATE `quest_template` q JOIN `quest_template` establishment ON establishment.`ID`=34378
SET q.`AllowableRaces`=establishment.`AllowableRaces`
WHERE q.`ID`=34844 AND q.`AllowableRaces`=33555378;
