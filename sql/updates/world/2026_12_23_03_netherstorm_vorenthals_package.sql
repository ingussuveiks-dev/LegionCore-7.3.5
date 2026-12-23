-- Restore both original quest-only contents of Voren'thal's Package.
START TRANSACTION;

SET @vorenthals_package := (
    (SELECT COUNT(*)=2 AND SUM(`Reference`=0 AND `LootMode`=1 AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1 AND
        ((`Item`=29796 AND ABS(`Chance`-98.4164)<0.00005 AND `QuestRequired`=0)
         OR (`Item`=30259 AND ABS(`Chance`-98.0059)<0.00005 AND `QuestRequired`=1)))=2
        FROM `item_loot_template` WHERE `Entry`=30260)
    AND EXISTS (SELECT 1 FROM `quest_template` WHERE `ID`=10507 AND `StartItem`=30260)
    AND (SELECT COUNT(*)=2 FROM `quest_objectives` WHERE `QuestID`=10507 AND `Type`=1
        AND `ObjectID` IN (29796,30259) AND `Amount`=1)
);

UPDATE `item_loot_template` SET `Chance`=100, `QuestRequired`=1
WHERE @vorenthals_package=1 AND `Entry`=30260 AND `Item` IN (29796,30259);

SET @vorenthals_package := NULL;
COMMIT;
