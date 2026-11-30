START TRANSACTION;

-- The Cataclysm Horde offer starts directly from Felgur. Leave the old quest retired.
UPDATE `quest_template_addon`
SET `PrevQuestID`=0
WHERE `ID`=5581 AND `PrevQuestID`=5381
  AND EXISTS (SELECT 1 FROM `disables` WHERE `sourceType`=1 AND `entry`=5381);

-- The three original portals share the admitted guardian encounter and retain their lock.
UPDATE `gameobject_template`
SET `Data2`=0,`Data3`=120000,`AiName`='',`ScriptName`='go_desolace_demon_portal'
WHERE `entry` IN (177398,177399,177400) AND `type`=10 AND `Data0`=1239 AND `Data2`=177400
  AND `Data3`=15000 AND `AiName`='SmartGameObjectAI' AND `ScriptName`='';

-- The guardian's actual death now supplies the original objective through native kill dispatch.
DELETE FROM `event_scripts` WHERE `id`=177400 AND `delay`=0 AND `command`=8 AND `datalong`=11937;
DELETE FROM `smart_scripts` WHERE `entryorguid`=177399 AND `source_type`=1 AND `id`=0 AND `link`=0
  AND `event_type`=70 AND `event_param1`=2 AND `action_type`=33 AND `action_param1`=11937 AND `target_type`=7;

COMMIT;
