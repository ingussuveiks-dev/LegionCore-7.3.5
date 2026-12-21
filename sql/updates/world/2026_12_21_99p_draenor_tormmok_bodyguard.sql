-- Release only alongside the matching Barracks actor and gossip implementation.
UPDATE creature_template SET ScriptName='npc_wod_tormmok_barracks'
WHERE entry=82656 AND ScriptName='';
UPDATE creature_template SET ScriptName='npc_wod_tormmok_bodyguard'
WHERE entry=86682 AND ScriptName='';

-- Native friendship standing, in points, for the two Tormmok rewards.
UPDATE quest_template_addon
SET RequiredMinRepFaction=1736, RequiredMinRepValue=10000
WHERE ID=36947 AND RequiredMinRepFaction=0 AND RequiredMinRepValue=0;

UPDATE quest_template_addon
SET RequiredMinRepFaction=1736, RequiredMinRepValue=20000
WHERE ID IN (37126,37180) AND RequiredMinRepFaction=0 AND RequiredMinRepValue=0;

-- Keep this migration outside the live updater until its spell script is linked.
START TRANSACTION;
-- Reclaiming's create-item effect targets its caster. Use the actual clicker and retain the original sword GUID.
UPDATE npc_spellclick_spells SET cast_flags=1
WHERE npc_entry=87541 AND spell_id=175024 AND cast_flags=0 AND user_type=0 AND add_npc_flag=1;

DELETE FROM spell_script_names WHERE spell_id=175024 AND ScriptName='spell_wod_tormmok_reclaim_sword';
INSERT INTO spell_script_names (spell_id, ScriptName) VALUES (175024, 'spell_wod_tormmok_reclaim_sword');

DELETE FROM spell_loot_template WHERE Entry=175024 AND Item=118545 AND Currency=0 AND Reference=0;
INSERT INTO spell_loot_template (Entry, Item, Currency, Reference, Chance, QuestRequired, LootMode, GroupId, MinCount, MaxCount, Comment)
VALUES (175024,118545,0,0,100,1,1,0,1,1,'Reclaiming - Tormmok''s sword');

-- Gate the first interaction on the faction quest and its native death objective.
-- The spell also checks the actual source, personal bodyguard and inventory when the cast completes.
DELETE FROM conditions
WHERE SourceTypeOrReferenceId=18 AND SourceGroup=87541 AND SourceEntry=175024 AND SourceId=0 AND ConditionTarget=0
  AND (ConditionTypeOrReference,ConditionValue1,ConditionValue2) IN ((9,37126,0),(41,37126,87538),(9,37180,0),(41,37180,87538));
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
    ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(18,87541,175024,0,0,9,0,37126,0,0,0,0,'','Sword - Alliance quest is active'),
(18,87541,175024,0,0,41,0,37126,87538,1,0,0,'','Sword - Alliance player defeated Dar''gud'),
(18,87541,175024,0,1,9,0,37180,0,0,0,0,'','Sword - Horde quest is active'),
(18,87541,175024,0,1,41,0,37180,87538,1,0,0,'','Sword - Horde player defeated Dar''gud');

-- Let the quest log clean up the sword if an accepted attempt is abandoned.
UPDATE quest_template SET ItemDrop1=118545, ItemDropQuantity1=1
WHERE ID IN (37126,37180) AND ItemDrop1=0 AND ItemDropQuantity1=0;
COMMIT;


