-- The visible starting Maiev casts the Awakening once. The native cast records marker 40422.
UPDATE `spell_area`
SET `classmask`=2048,`quest_start`=38668,`quest_end`=40422,`quest_end_status`=65,`autocast`=0
WHERE `spell`=191649 AND `area`=7873 AND `quest_start`=38669 AND `quest_end`=38669
 AND `quest_start_status`=1 AND `quest_end_status`=64 AND `aura_spell`=0
 AND `racemask`=0 AND `classmask`=0 AND `active_event`=0 AND `gender`=2 AND `autocast`=1;

-- 191649 applies this overlay and the native Equip Warglaives effect 164 removes it.
UPDATE `spell_area`
SET `classmask`=2048,`quest_start_status`=11,`quest_end_status`=11,`autocast`=0
WHERE `spell`=193284 AND `area`=7873 AND `quest_start`=38669 AND `quest_end`=38669
 AND `quest_start_status`=1 AND `quest_end_status`=64 AND `aura_spell`=0
 AND `racemask`=0 AND `classmask`=0 AND `active_event`=0 AND `gender`=2 AND `autocast`=1;

-- Gate a new cast by the native receipt while allowing the current five-second aura to finish.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (17,0,191649,0,0,8,0,40422,0,0,1,0,'','Demon Hunter Awakening - no prior awakening receipt');
