START TRANSACTION;

-- Barkerstout belongs to the interior after the original phase aura applies
-- server mask 2 and native phase 170. Keep the unburned and Horde keep intact.
UPDATE `gameobject` SET `phaseMask`=2,`PhaseId`='170'
WHERE `guid` IN (25190043,25190044) AND `id`=202567 AND `map`=1 AND `zoneId`=4709 AND `areaId`=4872
  AND `phaseMask`=1 AND `PhaseId`='';

COMMIT;
