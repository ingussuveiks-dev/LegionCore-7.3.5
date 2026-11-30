-- Reattach the original two Ota menus and the virtual Dartol credit.
START TRANSACTION;
SET @ota_original := (
    EXISTS (SELECT 1 FROM creature_template WHERE entry=34618 AND gossip_menu_id=0 AND faction=934 AND npcflag=1 AND AIName='' AND ScriptName='')
    AND EXISTS (SELECT 1 FROM creature WHERE id=34618 AND guid=112437 AND map=1 AND zoneId=331 AND areaId=420)
    AND NOT EXISTS (SELECT 1 FROM creature WHERE id=34618 AND guid<>112437)
    AND EXISTS (SELECT 1 FROM quest_template WHERE ID=26482 AND StartItem=46781)
    AND EXISTS (SELECT 1 FROM quest_objectives WHERE ID=251990 AND QuestID=26482 AND Type=0 AND StorageIndex=0 AND ObjectID=3691 AND Amount=1)
    AND EXISTS (SELECT 1 FROM creature_template WHERE entry=43105 AND faction=35)
    AND NOT EXISTS (SELECT 1 FROM creature WHERE id=43105)
    AND (SELECT COUNT(*) FROM creature_template WHERE entry IN(34620,34621) AND ScriptName='' AND AIName='')=2
    AND EXISTS (SELECT 1 FROM gossip_menu WHERE MenuID=10537 AND TextID=14575)
    AND EXISTS (SELECT 1 FROM gossip_menu WHERE MenuID=10539 AND TextID=14576)
    AND EXISTS (SELECT 1 FROM gossip_menu WHERE MenuID=10538 AND TextID=14577)
    AND EXISTS (SELECT 1 FROM gossip_menu_option WHERE MenuID=10537 AND OptionID=0 AND OptionBroadcastTextID=34854)
    AND EXISTS (SELECT 1 FROM gossip_menu_option WHERE MenuID=10539 AND OptionID=0 AND OptionBroadcastTextID=34856)
);
UPDATE creature_template SET ScriptName='npc_ashenvale_ota_wen' WHERE @ota_original AND entry=34618;
UPDATE quest_objectives SET ObjectID=43105, Description='Start the furbolg uprising' WHERE @ota_original AND ID=251990;
COMMIT;
