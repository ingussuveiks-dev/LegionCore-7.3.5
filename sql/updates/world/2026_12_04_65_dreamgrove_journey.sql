-- Restore the five Legion objectives after their private journey, encounter and transfer are linked.
UPDATE `quest_objectives` SET `Amount`=1
WHERE `QuestID`=40645 AND `Type`=0 AND `Amount`=0 AND
  ((`ID`=281082 AND `ObjectID`=73451) OR (`ID`=281979 AND `ObjectID`=103489) OR
   (`ID`=281952 AND `ObjectID`=103246) OR (`ID`=281084 AND `ObjectID`=101215) OR (`ID`=281085 AND `ObjectID`=101246));

INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(200083,'spell_dreamgrove_journey_transfer'),(204983,'spell_dreamgrove_journey_transfer'),
(199599,'spell_dreamgrove_meet_rensar')
ON DUPLICATE KEY UPDATE `ScriptName`=VALUES(`ScriptName`);

UPDATE `eventobject_template` SET `ScriptName`='eventobject_dreamgrove_journey_exit'
WHERE `entry`=43 AND `SpellID`=204983 AND `ScriptName`='';

UPDATE `creature_template` SET `ScriptName`='npc_dreamgrove_remulos'
WHERE `entry`=103489 AND `ScriptName`='' AND `AIName`='';

UPDATE `creature_template` SET `ScriptName`='npc_dreamgrove_nightmare', `minlevel`=98, `maxlevel`=110, `HealthScalingExpansion`=6
WHERE `entry` IN (101091,103240,103246,103742) AND `ScriptName`='' AND `AIName`='';

-- Link the original conversation slots to the existing matching Circle of Spirits spawns.
UPDATE `conversation_creature` SET `creatureGuid`=340035 WHERE `entry`=937 AND `id`=0 AND `creatureId`=103832 AND `creatureGuid`=8126393;
UPDATE `conversation_creature` SET `creatureGuid`=340039 WHERE `entry`=937 AND `id`=1 AND `creatureId`=101195 AND `creatureGuid`=8126395;
