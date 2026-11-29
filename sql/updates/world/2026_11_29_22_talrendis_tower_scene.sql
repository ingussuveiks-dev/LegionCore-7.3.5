-- Restore the Talrendis lookout's original Legion warning.
START TRANSACTION;

INSERT IGNORE INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`comment`)
VALUES (36660,4,0,'',14,0,100,0,0,0,36656,'Talrendis Marksman - Rigged to Blow warning');

UPDATE `gameobject_template`
SET `ScriptName`='go_azshara_talrendis_charge'
WHERE `type`=10 AND `Data1`=14476 AND `ScriptName`=''
  AND (`entry`,`Data2`) IN((197344,22494),(197345,22497),(197346,22498));

COMMIT;
