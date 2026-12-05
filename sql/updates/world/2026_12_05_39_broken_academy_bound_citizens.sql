-- Spell 181456 already summons the released citizen (91455). The placed bound citizen
-- did not consume its binding or acknowledge the rescue objective of quest 37466.
UPDATE `creature_template` SET `AIName`='SmartAI'
WHERE `entry`=91449 AND `AIName`='' AND `ScriptName`='';

-- Restore the normal bonus objective's 7.3.5 Order Resources reward.
UPDATE `quest_template` SET `RewardCurrencyID1`=1220, `RewardCurrencyQty1`=200
WHERE `ID`=37466 AND `RewardCurrencyID1`=0 AND `RewardCurrencyQty1`=0;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
 `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
 `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
 (18,91449,181456,0,0,32,0,16,0,0,0,0,'','Bound Citizen - player clicks'),
 (18,91449,181456,0,0,9,0,37466,0,0,0,0,'','Bound Citizen - active Broken Academy'),
 (18,91449,181456,0,0,35,0,1,5,4,0,0,'','Bound Citizen - within interaction range'),
 (18,91449,181456,0,0,36,0,0,0,0,0,0,'','Bound Citizen - living player'),
 (18,91449,181456,0,0,36,1,0,0,0,0,0,'','Bound Citizen - living rescue target'),
 (18,91449,181456,0,0,1,1,181454,0,0,0,0,'','Bound Citizen - native binding remains'),
 (22,1,91449,0,0,32,0,16,0,0,0,0,'','Bound Citizen - spell hit from a player'),
 (22,1,91449,0,0,9,0,37466,0,0,0,0,'','Bound Citizen - spell hit for active Broken Academy'),
 (22,1,91449,0,0,1,1,181454,0,0,0,0,'','Bound Citizen - acknowledge the first release');

INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_chance`,`event_flags`,`event_param1`,
 `action_type`,`action_param1`,`target_type`,`comment`)
VALUES
 (91449,0,0,1,'',8,100,1,181456,28,181454,1,'Bound Citizen - remove the binding when the release lands'),
 (91449,0,1,2,'',61,100,0,0,83,16777216,1,'Bound Citizen - consume the rescue click'),
 (91449,0,2,3,'',61,100,0,0,33,91449,7,'Bound Citizen - credit the rescuer and eligible group'),
 (91449,0,3,0,'',61,100,0,0,41,1,1,'Bound Citizen - remove the freed source and preserve its normal respawn');
