-- Cenarius's original encounter chest awards Seed of Corruption to an eligible herbalist.
START TRANSACTION;

DELETE FROM `gameobject_loot_template` WHERE `Entry`=67803 AND `Item`=136413;
INSERT INTO `gameobject_loot_template`
    (`Entry`,`Item`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
VALUES (67803,136413,0,100,1,0,0,1,1,'Seed of Corruption - Cenarius Felwort Mastery');

-- The rank-two passives remain learned when a higher gathering rank is active.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceGroup`=0 AND `SourceEntry`=40042
    AND `ConditionTypeOrReference`=25 AND `ConditionValue1` IN (193293,193296,193299,193302,193305,193308);
INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,40042,0,0,25,0,193293,0,0,0,0,'','Felwort Mastery - Aethril rank 2'),
    (19,0,40042,0,0,25,0,193296,0,0,0,0,'','Felwort Mastery - Dreamleaf rank 2'),
    (19,0,40042,0,0,25,0,193299,0,0,0,0,'','Felwort Mastery - Foxflower rank 2'),
    (19,0,40042,0,0,25,0,193302,0,0,0,0,'','Felwort Mastery - Fjarnskaggl rank 2'),
    (19,0,40042,0,0,25,0,193305,0,0,0,0,'','Felwort Mastery - Starlight Rose rank 2'),
    (19,0,40042,0,0,25,0,193308,0,0,0,0,'','Felwort Mastery - Felwort rank 2');

COMMIT;
