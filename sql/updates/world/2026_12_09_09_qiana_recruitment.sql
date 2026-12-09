-- Only Qiana in the field uses the conversation spell, until the player has spoken to her.
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (18,79446,155071,0,0,9,0,34646,0,0,0,0,'','Qiana speaks to players who still need the field conversation'),
       (18,79446,155071,0,0,36,0,0,0,0,0,0,'','Qiana speaks to a living player'),
       (18,79446,155071,0,0,35,0,1,5,4,0,0,'','Qiana speaks to a player within reach');

-- The original Lunarfall actor is the quest reward giver, with no second conversation action.
DELETE FROM `npc_spellclick_spells`
WHERE `npc_entry`=81948 AND `spell_id`=155071 AND `cast_flags`=1 AND `user_type`=0;
UPDATE `creature_template` SET `npcflag`=(`npcflag` & ~16777216)
WHERE `entry`=81948 AND (`npcflag` & 2)<>0
  AND NOT EXISTS (SELECT 1 FROM `npc_spellclick_spells` WHERE `npc_entry`=81948 AND `add_npc_flag`<>0);
