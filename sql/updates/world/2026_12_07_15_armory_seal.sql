-- Restore the two Armory quartermasters on the four native large plots.
-- Level 3 placements are reconstructed from the existing level 2 placements.
INSERT INTO garrison_building_creature (plotID, BuildID, id, map, position_x, position_y, position_z, orientation, building)
SELECT previous.plotID, 10, previous.id, IF(previous.id=79815,1153,1159),
       previous.position_x, previous.position_y, previous.position_z, previous.orientation, 0
FROM garrison_building_creature previous
WHERE previous.BuildID=9 AND previous.idx IN(8821,8822,8203,8206)
AND NOT EXISTS (
    SELECT 1 FROM garrison_building_creature live
    WHERE live.BuildID=10 AND live.plotID=previous.plotID AND live.id=previous.id
);

-- The weekly hidden quest records the gossip reward in the same transaction.
UPDATE quest_template
SET RewardCurrencyID1=1129, RewardCurrencyQty1=1
WHERE ID=36058 AND (Flags & 99328)=99328 AND RewardCurrencyID1=0 AND RewardCurrencyQty1=0;
