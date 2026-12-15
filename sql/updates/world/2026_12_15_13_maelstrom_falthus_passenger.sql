-- Falthus is the encounter vehicle for Geth'xun. Reserve spell-click boarding for that NPC.
INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
     `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
SELECT 18, 94721, 46598, 0, 0, 31, 0, 3, 97386, 0, 0, 0, '', 'Falthus - only Gethxun may use spell-click boarding'
WHERE EXISTS (SELECT 1 FROM `npc_spellclick_spells` WHERE `npc_entry` = 94721 AND `spell_id` = 46598)
  AND EXISTS (SELECT 1 FROM `vehicle_template_accessory` WHERE `EntryOrAura` = 94721 AND `accessory_entry` = 97386 AND `seat_id` = 2)
  AND NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 94721 AND `SourceEntry` = 46598
    AND `SourceId` = 0 AND `ElseGroup` = 0 AND `ConditionTypeOrReference` = 31 AND `ConditionTarget` = 0
    AND `ConditionValue1` = 3 AND `ConditionValue2` = 97386 AND `ConditionValue3` = 0 AND `NegativeCondition` = 0);
