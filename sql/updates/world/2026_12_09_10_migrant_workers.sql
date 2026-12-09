-- The original courtyard and Elodor spawns share a template but have different roles.
DELETE FROM `npc_spellclick_spells`
WHERE `npc_entry`=81912 AND `spell_id`=155071 AND `cast_flags`=1 AND `user_type`=0;
UPDATE `creature_template` SET `npcflag`=(`npcflag` & ~16777216)
WHERE `entry`=81912 AND NOT EXISTS (
    SELECT 1 FROM `npc_spellclick_spells` WHERE `npc_entry`=81912 AND `add_npc_flag`<>0);

UPDATE `creature` SET `npcflag`=1 WHERE `guid`=351769 AND `id`=81912 AND `map`=1158 AND `npcflag`=0;
UPDATE `creature` SET `npcflag`=2 WHERE `guid`=352621 AND `id`=81912 AND `map`=1116 AND `npcflag`=0;

UPDATE `gossip_menu_option` SET `OptionText`='Very good, Zipfizzle. Move out.'
WHERE `MenuID`=16609 AND `OptionID`=0 AND `OptionBroadcastTextID`=83641;

-- Only selecting the departure order earns the original 81660 credit.
UPDATE `smart_scripts` SET `link`=2,`event_type`=62,`event_param1`=16609,
    `comment`='Foreman Zipfizzle - On departure order - Credit Migrant Workers'
WHERE `entryorguid`=81912 AND `source_type`=0 AND `id`=1 AND `event_type`=64
  AND `action_type`=33 AND `action_param1`=81660;

INSERT INTO `smart_scripts`
    (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_chance`,`action_type`,`action_param1`,`target_type`,`comment`)
VALUES (81912,0,2,3,61,100,1,1,7,'Foreman Zipfizzle - On departure order credited - Announce departure'),
       (81912,0,3,0,61,100,72,0,7,'Foreman Zipfizzle - On departure announced - Close gossip')
ON DUPLICATE KEY UPDATE `id`=`smart_scripts`.`id`;

INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (15,16609,0,0,0,9,0,34778,0,0,0,0,'','Show departure order while Migrant Workers is incomplete'),
       (15,16609,0,0,0,22,0,1158,0,0,0,0,'','Show departure order in Lunarfall'),
       (15,16609,0,0,0,36,0,0,0,0,0,0,'','Show departure order to a living player'),
       (22,2,81912,0,0,9,0,34778,0,0,0,0,'','Credit only players who still need the departure order'),
       (22,2,81912,0,0,22,0,1158,0,0,0,0,'','Credit the departure order from Lunarfall'),
       (22,2,81912,0,0,36,0,0,0,0,0,0,'','Credit the departure order to a living player')
ON DUPLICATE KEY UPDATE `Comment`=`conditions`.`Comment`;

UPDATE `quest_template_addon` SET `PrevQuestID`=34778 WHERE `ID`=34779 AND `PrevQuestID`=0;
UPDATE `quest_template` SET `RewardNextQuest`=34779 WHERE `ID`=34778 AND `RewardNextQuest`=0;
