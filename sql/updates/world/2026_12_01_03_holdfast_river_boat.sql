START TRANSACTION;

-- Use a native one-seat water vehicle with a controlling rider. The
-- scripted cannon carrier and both of its accessories already have seats.
UPDATE `creature_template` SET `VehicleId`=628
WHERE `entry`=40854 AND `VehicleId`=0 AND `AIName`='' AND `ScriptName`=''
  AND EXISTS (SELECT 1 FROM `creature_template_wdb` WHERE `Entry`=40854 AND `Displayid1`=31160 AND `MovementInfoID`=225);

COMMIT;
