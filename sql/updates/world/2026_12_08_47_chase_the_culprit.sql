-- Use the 26972 player-owned summon and its existing trail aura. Retain the
-- fox's authored roaming row without granting its loot or progress at reset.
UPDATE `smart_scripts`
SET `action_type`=85, `action_param1`=193573, `action_param2`=2, `action_param3`=0,
    `target_type`=7, `comment`='Foxflower: gatherer summons Frenzied Fox with native spell'
WHERE `entryorguid`=241641 AND `source_type`=1 AND `id`=0 AND `event_type`=64
  AND `action_type`=12 AND `action_param1`=98235;

DELETE FROM `smart_scripts`
WHERE `entryorguid`=98235 AND `source_type`=0 AND
  ((`id`=0 AND `event_type`=1 AND `action_type`=33 AND `action_param1`=98235) OR
   (`id`=2 AND `event_type`=25 AND `action_type`=56 AND `action_param1`=129220));

-- A trail patch can be collected once by the fox's actual summoner.
INSERT IGNORE INTO `areatrigger_actions`
    (`entry`,`customEntry`,`id`,`moment`,`actionType`,`targetFlags`,`spellId`,
     `maxCharges`,`hitMaxCount`,`comment`) VALUES
    (5038,9756,0,1,0,4194312,193570,1,1,'Foxflower Scraps: one pickup by the summoner');

INSERT IGNORE INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES
    (9756,'areatrigger_gen_foxflower_scraps');

INSERT IGNORE INTO `spell_loot_template`
    (`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
    (193570,129220,0,0,100,1,1,0,1,1,'Foxflower Scraps: one quest bit'),
    (193570,124103,0,0,100,0,1,0,1,1,'Foxflower Scraps: ordinary herb after the final rank');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
    (22,1,241641,1,0,9,0,40026,0,0,0,0,'','Foxflower: gatherer is chasing the fox'),
    (22,1,241641,1,1,8,0,40028,0,0,0,0,'','Foxflower: gatherer earned the final rank'),
    (12,193570,129220,0,0,9,0,40026,0,0,0,0,'','Foxflower Scraps: quest bit while on the chase'),
    (12,193570,124103,0,0,8,0,40028,0,0,0,0,'','Foxflower Scraps: ordinary herb after the final rank');
