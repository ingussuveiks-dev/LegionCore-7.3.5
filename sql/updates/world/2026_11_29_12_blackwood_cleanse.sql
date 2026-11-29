-- One native herb cast creates one spirit, bound to the actually hit host.
START TRANSACTION;
SET @blackwood_scope := (
    (SELECT COUNT(*) FROM `creature_template` WHERE `entry` IN (33000,33043,33044) AND `AIName`='SmartAI' AND `ScriptName`='')=3
    AND EXISTS (SELECT 1 FROM `quest_objectives` WHERE `ID`=264908 AND `QuestID`=13545 AND `ObjectID`=33000 AND `Amount`=7)
    AND (SELECT COUNT(*) FROM `smart_scripts` WHERE `entryorguid`=33000 AND `source_type`=0 AND `id` IN (0,1) AND `event_type`=6 AND `action_type`=45)=2
    AND (SELECT COUNT(*) FROM `smart_scripts` WHERE `entryorguid` IN (33043,33044) AND `source_type`=0 AND `id`=1 AND `event_type`=8 AND `event_param1`=62092)=2
    AND NOT EXISTS (SELECT 1 FROM `spell_script_names` WHERE `spell_id`=62092)
);
UPDATE `creature_template` SET `ScriptName`='npc_darkshore_afflicted_blackwood'
WHERE @blackwood_scope AND `entry` IN (33043,33044);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_darkshore_spirit_of_corruption'
WHERE @blackwood_scope AND `entry`=33000;
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`)
SELECT 62092,'spell_darkshore_blessed_herb_bundle' WHERE @blackwood_scope;
DELETE FROM `smart_scripts` WHERE @blackwood_scope AND `source_type`=0 AND
    ((`entryorguid`=33000 AND `id` IN (0,1)) OR (`entryorguid` IN (33043,33044) AND `id`=1 AND `event_param1`=62092));
COMMIT;
