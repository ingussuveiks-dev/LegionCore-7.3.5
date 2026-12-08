-- Restore the two follow-ups to A Stolen Heart and the original Alliance handoff.
UPDATE `quest_template_addon` SET `PrevQuestID`=36162 WHERE `ID`=36134 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=36248 WHERE `ID`=36136 AND `PrevQuestID`=0;

INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
     `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES
    (25394051,84185,1116,6721,7319,1,1,'',7243,1718,98.1352,2.14,180);

UPDATE `creature_template` SET `ScriptName`='npc_gorgorek_awakening_guide'
WHERE `entry` IN (84185,88530) AND `ScriptName`='' AND `AIName`='';
UPDATE `creature_template` SET `ScriptName`='npc_gorgorek_awakening_duurg'
WHERE `entry`=84153 AND `ScriptName`='' AND `AIName`='';
UPDATE `creature_template` SET `ScriptName`='npc_gorgorek_awakening_sleeper'
WHERE `entry`=84177 AND `ScriptName`='' AND `AIName`='';

-- 176779 applies scene 887 and records the personal dialogue objective.
-- Set a finite presentation timeout for a client that never acknowledges it.
INSERT INTO `spell_scene` (`SceneScriptPackageID`,`MiscValue`,`PlaybackFlags`,`CustomDuration`,`ScriptName`,`comment`)
SELECT 1037,887,16,120000,'scene_gorgorek_awakening','Gorgrond - The Sleepers - Play Scene 176779'
WHERE NOT EXISTS (SELECT 1 FROM `spell_scene` WHERE `MiscValue`=887);
