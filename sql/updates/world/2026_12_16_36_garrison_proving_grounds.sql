-- The original Draenor questgivers admit their faction to the existing solo queue.
UPDATE `creature_template`
SET `ScriptName` = 'npc_proving_grounds_trial_master_rotun_queue'
WHERE `ScriptName` = '' AND `npcflag` & 1 AND
      ((`entry` = 79953 AND `gossip_menu_id` = 0) OR (`entry` = 79740 AND `gossip_menu_id` = 16450));
