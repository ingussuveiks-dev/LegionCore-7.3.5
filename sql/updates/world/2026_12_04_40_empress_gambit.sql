-- Start the Heart of Fear encounter only at the original battlefield guide.
START TRANSACTION;
UPDATE `creature_template` SET `ScriptName`='npc_dread_wastes_malik'
  WHERE `entry`=62774 AND `AIName`='SmartAI' AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_dread_wastes_gambit_vizier'
  WHERE `entry`=66791 AND `AIName`='SmartAI' AND `ScriptName`='';

INSERT IGNORE INTO `conditions`
 (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
  `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
 (15,62774,0,0,0,23,0,6435,0,0,0,0,'','The Empress Gambit: only offer the event outside the Heart of Fear');

-- Preserve Malik's original respawn behavior and all unrelated quest relations.
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND
 ((`entryorguid`=62774 AND
   ((`id`=1 AND `action_type`=81) OR (`id`=2 AND `action_type`=53 AND `action_param2`=62774) OR
    (`id`=3 AND `action_type`=72) OR (`id`=4 AND `action_type`=12 AND `action_param1`=66791) OR
    (`id` IN (5,7,9) AND `action_type`=1) OR
    (`id` IN (6,8,10) AND `action_type`=45 AND `target_param1`=66791) OR
    (`id`=11 AND `action_type`=33 AND `action_param1`=66776))) OR
  (`entryorguid`=66791 AND
   ((`id` IN (0,2,4,6,8) AND `action_type`=1) OR
    (`id` IN (1,3,5) AND `action_type`=45 AND `target_param1`=62774) OR
    (`id`=7 AND `action_type`=51 AND `target_param1`=62774) OR (`id`=9 AND `action_type`=41))));
COMMIT;
