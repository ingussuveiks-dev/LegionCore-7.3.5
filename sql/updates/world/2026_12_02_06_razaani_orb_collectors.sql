-- The two original summon spells use the same Razaani light orbs.
START TRANSACTION;

UPDATE `creature_template` SET `ScriptName`='npc_razaani_quest_orb'
WHERE `entry` IN (20635,20771) AND `ScriptName`='' AND `AIName`='';

UPDATE `creature_template` SET `ScriptName`='npc_razaani_orb_collector'
WHERE `entry` IN (21926,22333) AND `ScriptName`='' AND `AIName`='';

COMMIT;
