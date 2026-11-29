-- The Legion quest has no displayed objective. Persist the actual defeat
-- as one hidden counter so old auto-complete slots cannot skip the battle.
START TRANSACTION;
SET @wrathspine_scope := (
    EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=34423 AND `AIName`='SmartAI' AND `ScriptName`='')
    AND EXISTS (SELECT 1 FROM `creature_questender` WHERE `id`=34423 AND `quest`=13899)
    AND EXISTS (SELECT 1 FROM `creature_queststarter` WHERE `id`=34423 AND `quest`=13900)
    AND NOT EXISTS (SELECT 1 FROM `quest_objectives` WHERE `QuestID`=13899 OR `ID`=940008)
    AND (SELECT COUNT(*) FROM `smart_scripts` WHERE `entryorguid`=34423 AND `source_type`=0 AND `id` IN (1,2,3) AND `action_type` IN (1,2))=3
);
INSERT INTO `quest_objectives`
    (`ID`,`QuestID`,`Type`,`StorageIndex`,`ObjectID`,`Amount`,`Flags`,`Flags2`,`TaskStep`,`Description`,`Bugged`,`VerifiedBuild`)
SELECT 940008,13899,0,0,34423,1,8,0,0,'Defeat Warlord Wrathspine',0,0 WHERE @wrathspine_scope;
UPDATE `creature_template` SET `ScriptName`='npc_darkshore_warlord_wrathspine'
WHERE @wrathspine_scope AND `entry`=34423;
DELETE FROM `smart_scripts` WHERE @wrathspine_scope AND `entryorguid`=34423 AND `source_type`=0 AND `id` IN (1,2,3);
COMMIT;
