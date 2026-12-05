-- Wrynnfall contains the authentic Fel Bat arrival and altar. Let the active Warlock use the native guise here.
UPDATE `spell_area`
SET `classmask`=256,`quest_end_status`=8
WHERE `spell`=218545 AND `area`=8553 AND `quest_start`=43254 AND `quest_end`=43254
 AND `quest_start_status`=8 AND `quest_end_status`=66 AND `aura_spell`=0
 AND `racemask`=0 AND `classmask`=0 AND `active_event`=0 AND `gender`=2 AND `autocast`=1;

-- The self cast must also check the objective on the actual caster. Keep the Tol Barad branch independent.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (17,0,218545,0,0,23,0,8553,0,0,1,0,'','Jergosh disguise - outside Wrynnfall'),
       (17,0,218545,0,1,41,0,43254,110606,1,1,0,'','Jergosh disguise - Portal Overload objective still pending');