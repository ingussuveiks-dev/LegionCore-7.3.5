-- Keep the Mjordin Combatant's original SmartAI combat spells.
UPDATE `creature_template` SET `ScriptName`='npc_icecrown_mjordin_combatant'
WHERE `entry`=30037 AND `AIName`='SmartAI' AND `ScriptName`='';
