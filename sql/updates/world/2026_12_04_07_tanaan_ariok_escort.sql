-- The scripted escort, altar and bridge events now cast their original spells.
UPDATE `spell_area`
SET `quest_start_status` = 8, `quest_end` = 0, `quest_end_status` = 0, `autocast` = 0
WHERE `spell` IN (161625, 161637, 161771, 164877, 165061, 169070)
 AND `quest_start` = 34423 AND `quest_end` = 34423 AND `quest_start_status` = 10 AND `quest_end_status` = 64;

UPDATE `quest_template_addon` SET `PrevQuestID` = 34422
WHERE `ID` = 34423 AND `PrevQuestID` = 0;

UPDATE `spell_scene` SET `ScriptName` = 'scene_ariok_reveal'
WHERE `MiscValue` = 694 AND `SceneScriptPackageID` = 940 AND COALESCE(`ScriptName`, '') = '';

UPDATE `creature_template` SET `ScriptName` = 'npc_wod_blood_ritual_orb'
WHERE `entry` = 83670 AND COALESCE(`ScriptName`, '') = '';

-- Preserve the actual clicked orb as the spell's explicit target.
UPDATE `npc_spellclick_spells` SET `cast_flags` = 1
WHERE `npc_entry` = 83670 AND `spell_id` = 167955 AND `cast_flags` = 3;

INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
    `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
    `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
SELECT 15, 16641, 0, 0, 0, 9, 0, 34423, 0, 0, 0, 0, '', 'Ariok escort dialogue requires active Altar Altercation'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 16641
    AND `SourceEntry` = 0 AND `SourceId` = 0 AND `ElseGroup` = 0 AND `ConditionTypeOrReference` = 9
    AND `ConditionTarget` = 0 AND `ConditionValue1` = 34423 AND `ConditionValue2` = 0 AND `ConditionValue3` = 0);

INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
    `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
    `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
SELECT 18, 83670, 167955, 0, 0, 41, 0, 34423, 78975, 1, 0, 0, '', 'Reach the Bleeding Altar with Ariok before breaking an orb'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 83670
    AND `SourceEntry` = 167955 AND `SourceId` = 0 AND `ElseGroup` = 0 AND `ConditionTypeOrReference` = 41
    AND `ConditionTarget` = 0 AND `ConditionValue1` = 34423 AND `ConditionValue2` = 78975 AND `ConditionValue3` = 1);
