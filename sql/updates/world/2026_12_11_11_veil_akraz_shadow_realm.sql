-- The original elixir grants the quest objective and screen aura at Zellek's hut.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
 `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
 `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
 (17,0,162565,0,0,9,0,34830,0,0,0,0,'','Major Elixir of Shadows requires Behind the Veil'),
 (17,0,162565,0,0,23,0,7400,0,0,0,0,'','Drink the Major Elixir at Zellek''s Hut');

-- Preserve the placed shadow-realm actors' legacy visibility mask.
INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES (6722,201,2,'',0,'Veil Akraz shadow realm after the Major Elixir of Shadows');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
 `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
 `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
 (23,6722,201,0,0,23,0,7400,0,0,0,0,'','Inside Zellek''s Hut'),
 (23,6722,201,0,0,28,0,34830,0,0,0,0,'','Major Elixir objective completed'),
 (23,6722,201,0,0,14,0,34942,0,0,0,0,'','Back from Beyond has not started'),
 (23,6722,201,0,1,23,0,7400,0,0,0,0,'','Inside Zellek''s Hut'),
 (23,6722,201,0,1,8,0,34830,0,0,0,0,'','Behind the Veil rewarded'),
 (23,6722,201,0,1,14,0,34942,0,0,0,0,'','Back from Beyond has not started'),
 (23,6722,201,0,2,23,0,7127,0,0,0,0,'','Inside Veil Akraz'),
 (23,6722,201,0,2,28,0,34830,0,0,0,0,'','Major Elixir objective completed'),
 (23,6722,201,0,2,14,0,34942,0,0,0,0,'','Back from Beyond has not started'),
 (23,6722,201,0,3,23,0,7127,0,0,0,0,'','Inside Veil Akraz'),
 (23,6722,201,0,3,8,0,34830,0,0,0,0,'','Behind the Veil rewarded'),
 (23,6722,201,0,3,14,0,34942,0,0,0,0,'','Back from Beyond has not started');

-- Restore the original presentation when returning to the realm during these quests.
INSERT IGNORE INTO `spell_area`
(`spell`,`area`,`quest_start`,`quest_end`,`aura_spell`,`racemask`,`classmask`,`active_event`,
 `gender`,`autocast`,`quest_start_status`,`quest_end_status`)
VALUES (162563,7400,34830,34942,0,0,0,0,2,1,66,1),
       (162563,7127,34830,34942,0,0,0,0,2,1,66,1);
