-- Restore two existing Wildwood Wash patrols from their recorded waypoint paths.
-- The other Scavenger placements retain their effective corpse flags and template addon.
START TRANSACTION;
INSERT INTO creature_addon (guid, path_id, bytes2, auras)
SELECT c.guid, c.guid, 1, '123167'
FROM creature c
WHERE c.guid IN (303911,303912) AND c.id=84402 AND c.map=1116 AND c.areaId=7153
  AND c.dynamicflags=0 AND c.unit_flags=0
  AND EXISTS (SELECT 1 FROM waypoint_data w WHERE w.id=c.guid AND w.entry=84402)
ON DUPLICATE KEY UPDATE guid=creature_addon.guid;
UPDATE creature c JOIN creature_addon a ON a.guid=c.guid
SET c.unit_flags=32768
WHERE c.guid IN (303911,303912) AND c.id=84402 AND c.map=1116 AND c.areaId=7153
  AND c.unit_flags=0 AND c.dynamicflags=0 AND a.path_id=c.guid
  AND a.bytes1=0 AND a.bytes2=1 AND a.auras='123167';
UPDATE creature c JOIN creature_template t ON t.entry=c.id
SET c.dynamicflags=t.dynamicflags
WHERE c.id=84402 AND c.dynamicflags=0 AND t.dynamicflags=64
  AND NOT (c.guid IN (303911,303912) AND c.map=1116 AND c.areaId=7153 AND c.unit_flags=32768);
UPDATE creature_template
SET unit_flags=unit_flags | 2, unit_flags2=unit_flags2 & ~1, dynamicflags=0
WHERE entry=84402 AND unit_flags=536904448 AND unit_flags2=2049 AND dynamicflags=64;
COMMIT;
