UPDATE `smart_scripts` SET `event_type`=61, `target_type`=23,
    `comment`='Krikka - On ritual timeout - Remove the owner ritual summon controller'
WHERE `entryorguid`=83649 AND `source_type`=0 AND `id`=11 AND `event_type`=60
  AND `event_param1`=0 AND `event_param2`=0 AND `action_type`=28 AND `action_param1`=172375 AND `target_type`=18;

UPDATE `smart_scripts` SET `link`=11
WHERE `entryorguid`=83649 AND `source_type`=0 AND `id`=19 AND `event_type`=61
  AND `link`=0 AND `action_type`=28 AND `action_param1`=173469 AND `target_type`=23;

INSERT IGNORE INTO `spell_area`
(`spell`,`area`,`quest_start`,`quest_end`,`aura_spell`,`racemask`,`classmask`,`active_event`,
 `gender`,`autocast`,`quest_start_status`,`quest_end_status`) VALUES
(172375,6722,35009,0,0,0,0,0,2,0,10,0),
(172791,6722,35009,0,0,0,0,0,2,0,10,0),
(173469,6722,35009,0,0,0,0,0,2,0,10,0);

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,2,80481,0,0,1,0,172375,0,0,1,0,'','Krikka starts the ritual only when the invoker has no active ritual controller');
