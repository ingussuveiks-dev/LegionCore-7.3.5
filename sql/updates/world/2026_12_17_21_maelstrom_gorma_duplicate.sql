-- Keep the phase 7606 Gorma Windspeaker in the Maelstrom.
-- The unphased spawn at the same point duplicates her and her gossip.
DELETE duplicate
FROM creature AS duplicate
JOIN creature AS original ON original.guid=339807
    AND original.id=duplicate.id AND original.map=duplicate.map
    AND original.zoneId=duplicate.zoneId AND original.areaId=duplicate.areaId
    AND original.position_x=duplicate.position_x AND original.position_y=duplicate.position_y
    AND original.position_z=duplicate.position_z AND original.orientation=duplicate.orientation
    AND original.spawnMask=duplicate.spawnMask AND original.phaseMask=duplicate.phaseMask
    AND original.PhaseId='7606'
WHERE duplicate.guid=360578 AND duplicate.id=111739
    AND duplicate.map=1469 AND duplicate.zoneId=7745 AND duplicate.areaId=7753
    AND duplicate.PhaseId='';
