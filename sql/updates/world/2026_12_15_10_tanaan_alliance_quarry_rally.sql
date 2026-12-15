-- Vindicator Maraad's real Alliance reward sends the nearby Exarch Maladaar rally.
UPDATE creature_template
SET ScriptName = 'npc_tanaan_quarry_maraad'
WHERE Entry = 78554 AND AIName = '' AND ScriptName = '';