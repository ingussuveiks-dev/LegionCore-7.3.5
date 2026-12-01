START TRANSACTION;

-- Legion spawns 74347 and raises 74434 through the original 74875 death LINK.
UPDATE `instance_encounters` SET `creditEntry`=74347
WHERE `entry`=1663 AND `difficulty`=1 AND `creditType`=0 AND `creditEntry`=7357;
UPDATE `instance_encounters` SET `creditEntry`=74434,`lastEncounterDungeon`=20
WHERE `entry`=1666 AND `difficulty`=1 AND `creditType`=0 AND `creditEntry`=7358 AND `lastEncounterDungeon`=0;

UPDATE `creature_template` SET `ScriptName`='npc_razorfen_koristrasza_landing'
WHERE `entry`=74889 AND `AIName`='' AND `ScriptName`=''
  AND EXISTS (SELECT 1 FROM `creature_template_wdb` WHERE `Entry`=74889 AND `Displayid1`=52356);

INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Sound`,`BroadcastTextID`,`comment`)
SELECT 74888,0,0,'We have done it. I will take the phylactery into safekeeping. Amnennar will no longer control the Quilboar nor threaten Kalimdor.',12,0,100,43601,78051,'Koristrasza - Amnennar defeated'
WHERE EXISTS (SELECT 1 FROM `creature_questender` WHERE `id`=74888 AND `quest`=33514)
  AND NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=74888 AND `GroupID`=0);

COMMIT;
