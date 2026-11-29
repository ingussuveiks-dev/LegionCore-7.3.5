-- Both original flower models use the same gathering-loot reference.
START TRANSACTION;

INSERT IGNORE INTO `gameobject_loot_template`
(`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
VALUES (27751,49815,0,0,100,1,1,0,1,1,'Budding Flower - Unusual Flower Bud');

UPDATE `gameobject_template`
SET `ScriptName`='go_barrens_budding_flower'
WHERE `entry` IN(201737,201738) AND `type`=50 AND `Data0`=259 AND `Data1`=27751
  AND `AIName`='' AND `ScriptName`='';

-- Reward already consumes the ten buds. Keep the same quantity for abandonment.
UPDATE `quest_template`
SET `ItemDrop1`=49815, `ItemDropQuantity1`=10
WHERE `ID` IN(24542,25028) AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

COMMIT;
