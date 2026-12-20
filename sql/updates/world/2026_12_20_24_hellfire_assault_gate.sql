-- Credit the real reinforced-gate breach and retain Mar'tak's later retreat cleanup.
UPDATE instance_encounters SET creditType=2,comment='Hellfire Assault'
WHERE entry=1778 AND creditEntry=93023 AND creditType=0;
DELETE FROM creature_ai_instance WHERE entry=93023 AND bossid=0 AND instanceId=1448;

-- These original encounter rows were present but their templates did not select SmartAI.
UPDATE creature_template SET AIName='SmartAI' WHERE entry=93023 AND AIName='' AND ScriptName='';
UPDATE creature_template SET ScriptName='npc_hfc_assault_cannon' WHERE entry=90018 AND AIName='' AND ScriptName='';
UPDATE creature_template SET ScriptName='npc_hfc_assault_gate' WHERE entry=90019 AND AIName='' AND ScriptName='';

-- The instance records each eligible participant's one weekly Tome roll on the actual breach.
UPDATE gameobject_loot_template SET Chance=100,QuestRequired=1,LootMode=23
WHERE Entry=243309 AND Item=127115 AND Reference=0 AND Currency=0;
-- Keep the original munitions dispense, power gain and opening round linked.
-- The scoped cannon supplies the actual nearby, eligible player to this event.
UPDATE smart_scripts SET event_type=38,event_param1=4,event_param2=4
WHERE source_type=0 AND entryorguid=90018 AND id=10 AND link=11 AND event_type=10 AND action_type=28 AND action_param1=180079;

