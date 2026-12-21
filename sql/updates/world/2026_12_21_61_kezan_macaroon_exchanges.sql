-- The original gossip events make the player cast 66780/66781/66782 on themselves.
-- Those spells consume 5/3/2 stacks of macaroons and create the corresponding quest item.
DELETE FROM npc_vendor
WHERE (entry, item) IN ((35126, 47045), (35128, 47046), (35130, 47047))
  AND slot = 0 AND maxcount = 0 AND incrtime = 0 AND ExtendedCost = 0 AND type = 1;

UPDATE creature spawn
SET npcflag = 1
WHERE map = 648 AND areaId = 4773 AND npcflag = 128
  AND (guid, id) IN ((190789, 35126), (189664, 35128), (190792, 35130))
  AND NOT EXISTS (SELECT 1 FROM npc_vendor stock WHERE stock.entry = spawn.id);

UPDATE creature_template seller
SET npcflag = (npcflag & ~128) | 1
WHERE (entry, gossip_menu_id) IN ((35126, 10620), (35128, 10622), (35130, 10624))
  AND NOT EXISTS (SELECT 1 FROM npc_vendor stock WHERE stock.entry = seller.entry);

UPDATE gossip_menu_option
SET OptionBroadcastTextID = CASE MenuID WHEN 10620 THEN 35354 WHEN 10622 THEN 35363 WHEN 10624 THEN 35383 END
WHERE MenuID IN (10620, 10622, 10624) AND OptionID = 0 AND OptionBroadcastTextID = 0;

-- Each active shopping quest is an alternative, not a simultaneous requirement.
UPDATE conditions
SET ElseGroup = 1
WHERE SourceTypeOrReferenceId = 15 AND SourceGroup IN (10620, 10622, 10624)
  AND SourceEntry = 0 AND SourceId = 0 AND ElseGroup = 0 AND ConditionTypeOrReference = 9
  AND ConditionTarget = 0 AND ConditionValue1 = 14110 AND NegativeCondition = 0;

-- Check the same eligibility again when SmartAI receives the gossip selection.
INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
     ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, Comment)
SELECT rule.source_type, IF(rule.source_type = 15, shop.menu, 1),
       IF(rule.source_type = 15, 0, shop.seller), 0, branch.else_group,
       rule.condition_type, 0,
       CASE rule.check_kind WHEN 0 THEN branch.quest WHEN 1 THEN 47044 ELSE shop.outfit END,
       CASE rule.check_kind WHEN 0 THEN 0 WHEN 1 THEN shop.price ELSE 1 END,
       IF(rule.check_kind = 2, 1, 0), IF(rule.check_kind = 2, 1, 0),
       CASE rule.check_kind
           WHEN 0 THEN 'Kezan outfit exchange requires an active shopping quest'
           WHEN 1 THEN 'Kezan outfit exchange requires the native macaroon price'
           ELSE 'Kezan outfit exchange requires the requested piece to be unowned'
       END
FROM (
    SELECT 35126 AS seller, 10620 AS menu, 47045 AS outfit, 5 AS price
    UNION ALL SELECT 35128, 10622, 47046, 3
    UNION ALL SELECT 35130, 10624, 47047, 2
) shop
CROSS JOIN (SELECT 0 AS else_group, 14109 AS quest UNION ALL SELECT 1, 14110) branch
CROSS JOIN (
    SELECT 22 AS source_type, 9 AS condition_type, 0 AS check_kind
    UNION ALL SELECT 15, 2, 1
    UNION ALL SELECT 22, 2, 1
    UNION ALL SELECT 15, 2, 2
    UNION ALL SELECT 22, 2, 2
) rule;
