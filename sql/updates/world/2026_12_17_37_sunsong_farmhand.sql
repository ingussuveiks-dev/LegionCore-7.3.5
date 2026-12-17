-- A Second Hand becomes available once the boulder expansion is complete and the Tillers are Exalted.
UPDATE quest_template_addon
SET PrevQuestID=30574,RequiredMinRepFaction=1272,RequiredMinRepValue=42000
WHERE ID=30534 AND PrevQuestID IN(0,30574) AND RequiredMinRepFaction IN(0,1272);

-- Keep existing questgiver, vendor, and SmartAI interactions on each friend.
UPDATE creature_template SET ScriptName='npc_sunsong_farmhand_candidate'
WHERE entry IN(58709,58647,58708,58707,57402,57298,58761,58705,58710,58706)
AND ScriptName IN('','npc_sunsong_farmhand_candidate');
