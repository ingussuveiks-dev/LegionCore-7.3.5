-- The outbound transporter in Azzakel's room is 231737. 231736 is in the opposite room.
UPDATE `gameobject_template`
SET `ScriptName`='auchindoun_teronogor_gameobject_soul_transporter_01'
WHERE `entry`=231737 AND `type`=22 AND `Data0`=164001 AND `ScriptName`='';

UPDATE `gameobject_template` SET `ScriptName`=''
WHERE `entry`=231736 AND `type`=22 AND `Data0`=164001 AND `ScriptName`='auchindoun_teronogor_gameobject_soul_transporter_01';
