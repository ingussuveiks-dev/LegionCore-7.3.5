-- Bind the SI:7 scene to the quest Jasper. The script checks the exact spawn and phase.
UPDATE creature_template
SET ScriptName='npc_stormwind_imposter_jasper'
WHERE entry=106000 AND AIName='' AND ScriptName='';
