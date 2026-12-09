-- The original escort spell summons Yrel 76054 for the accepted A Hero's Welcome quest.
UPDATE `creature_template` SET `ScriptName`='npc_embaari_yrel'
WHERE `entry`=76054 AND `ScriptName`='' AND `AIName`='';

-- Matching BroadcastText carries the original voice and localized wording.
INSERT INTO `creature_text`
    (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`Comment`)
VALUES (76054,4,0,'',12,0,100,0,0,45667,82539,'Yrel warns the player before Gloomshade Grove'),
       (76054,5,0,'',12,0,100,0,0,45600,82554,'Yrel greets Samaara at Embaari Village'),
       (76054,6,0,'',12,0,100,0,0,45601,82553,'Yrel replies to Samaara at Embaari Village')
ON DUPLICATE KEY UPDATE `GroupID`=`creature_text`.`GroupID`;
