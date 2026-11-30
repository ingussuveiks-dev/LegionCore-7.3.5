START TRANSACTION;

-- Legion spell 83105 creates object 205060 at a radius from the dying bear for 60 seconds.
UPDATE `smart_scripts`
SET `link`=0,`action_type`=11,`action_param1`=83105,`action_param2`=2,`target_type`=1,
    `comment`='Diseased Black Bear - On death - Cast Plague Tangle around the corpse'
WHERE `entryorguid`=1815 AND `source_type`=0 AND `id`=0 AND `link`=1 AND `event_type`=6
  AND `action_type`=50 AND `action_param1`=205060 AND `action_param2`=5 AND `target_type`=7;

-- The original gathering template already uses lock 1702 and loot reference 31797.
INSERT IGNORE INTO `gameobject_loot_template`
(`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
VALUES (31797,60679,0,0,100,1,1,0,1,1,'Plague Tangle - Latent Disease');

UPDATE `quest_template`
SET `ItemDrop1`=60679,`ItemDropQuantity1`=20
WHERE `ID`=26934 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

COMMIT;
