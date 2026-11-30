-- Use the native capture spells and a single passive NPC passenger seat.
START TRANSACTION;

SET @mirror_original := (
    EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=48752 AND `VehicleId`=0 AND `AIName`='' AND `ScriptName`='')
    AND EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=45642 AND `VehicleId`=1126)
    AND NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=48752)
    AND NOT EXISTS (SELECT 1 FROM `spell_script_names` WHERE `spell_id` IN (-90976, 90976, -90874, 90874))
    AND NOT EXISTS (SELECT 1 FROM `conditions` WHERE (`SourceTypeOrReferenceId`=13 AND `SourceEntry`=90874) OR
        (`SourceTypeOrReferenceId`=19 AND `SourceEntry`=28538))
    AND NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=48752 AND `GroupID`=0)
    AND EXISTS (SELECT 1 FROM `smart_scripts` WHERE `entryorguid`=48752 AND `source_type`=0 AND `id`=0
        AND `event_type`=60 AND `event_param1`=1000 AND `event_param2`=2000 AND `action_type`=33 AND `action_param1`=48752 AND `target_type`=18)
    AND EXISTS (SELECT 1 FROM `creature_queststarter` WHERE `id`=2278 AND `quest`=28538)
    AND EXISTS (SELECT 1 FROM `quest_template_addon` WHERE `ID`=28538 AND `PrevQuestID`=0)
);

UPDATE `creature_template` SET `VehicleId`=1126, `ScriptName`='npc_hillsbrad_banshee_carrier'
WHERE @mirror_original AND `entry`=48752;

DELETE FROM `smart_scripts` WHERE @mirror_original AND `entryorguid`=48752 AND `source_type`=0 AND `id`=0;

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT 90976, 'spell_hillsbrad_banshee_mirror' WHERE @mirror_original
UNION ALL
SELECT 90874, 'spell_hillsbrad_banshee_lift' WHERE @mirror_original;

INSERT INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
 `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`)
SELECT 19, 0, 28538, 0, 0, 8, 0, 28587, 0, 0, 0, 'Cry of the Banshee requires rewarded Aid of the Frostwolf' WHERE @mirror_original
UNION ALL
SELECT 13, 1, 90874, 0, 0, 31, 0, 3, 48741, 0, 0, 'Carried by Banshee can select a Sofera Operative' WHERE @mirror_original
UNION ALL
SELECT 13, 1, 90874, 0, 1, 31, 0, 3, 48742, 0, 0, 'Carried by Banshee can select a Sofera Assassin' WHERE @mirror_original;

INSERT INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`comment`)
SELECT 48752,0,0,'',12,0,100,0,0,0,48963,'Banshee picks up an agent' WHERE @mirror_original
UNION ALL
SELECT 48752,0,1,'',12,0,100,0,0,0,48964,'Banshee picks up an agent' WHERE @mirror_original
UNION ALL
SELECT 48752,0,2,'',12,0,100,0,0,0,48965,'Banshee picks up an agent' WHERE @mirror_original;

COMMIT;
