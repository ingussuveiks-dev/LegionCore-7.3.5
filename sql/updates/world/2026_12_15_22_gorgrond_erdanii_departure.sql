-- The private 172933 summon plays the recorded farewell after 36833.
UPDATE creature_template
SET ScriptName='npc_gorgrond_erdanii_departure'
WHERE entry=86521 AND AIName='' AND ScriptName='';
