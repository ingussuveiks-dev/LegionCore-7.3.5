-- Retain the original Stolen Sha'tari Vault, lock and item on each raid difficulty.
UPDATE `quest_template_addon` SET `PrevQuestID`=36007 WHERE `ID`=36012 AND `PrevQuestID`=0;
UPDATE `gameobject_loot_template` SET `LootMode`=23 WHERE `Entry`=55472 AND `Item`=115494 AND `LootMode`=19 AND `QuestRequired`=1;
UPDATE `gameobject_template` SET `Data30`=55472, `ScriptName`='go_foundry_shatari_vault' WHERE `entry`=234745 AND `type`=3 AND `Data0`=1691 AND `Data1`=55472 AND `Data8`=36012 AND `Data30`=0 AND `ScriptName`='';

-- Keep the native encounter bit and credit it after the last of the three Maidens dies.
UPDATE `instance_encounters` SET `creditType`=2 WHERE `entry`=1695 AND `difficulty`=-1 AND `creditType`=0 AND `creditEntry`=77557;
